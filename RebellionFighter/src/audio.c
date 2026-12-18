#include <stdio.h>
#include <SDL2/SDL_mixer.h>
#include "assets.h"
#include "audio.h"

#define VOICE_CHANNEL 0
#define MUSIC_VOLUME 80
#define MUSIC_DUCKED 40   /* music gets quieter while someone talks on the radio */

typedef struct {
    const char *file;
    int volume;   /* 0..128 */
} SfxInfo;

static const SfxInfo SFX[SFX_COUNT] = {
    [SFX_LASER_PLAYER]   = {"audio/laser_player.wav", 40},
    [SFX_LASER_ENEMY]    = {"audio/laser_enemy.wav", 50},
    [SFX_LASER_HEAVY]    = {"audio/laser_heavy.wav", 70},
    [SFX_EXPLOSION]      = {"audio/explosion.wav", 100},
    [SFX_EXPLOSION_BIG]  = {"audio/explosion_big.wav", 128},
    [SFX_HIT]            = {"audio/hit.wav", 60},
    [SFX_HURT]           = {"audio/hurt.wav", 110},
    [SFX_MENU_MOVE]      = {"audio/menu_move.wav", 60},
    [SFX_MENU_SELECT]    = {"audio/menu_select.wav", 80},
    [SFX_ALARM]          = {"audio/alarm.wav", 70},
    [SFX_WHOOSH]         = {"audio/whoosh.wav", 70},
    [SFX_POWERUP]        = {"audio/powerup.wav", 90},
    [SFX_SHIELD_HIT]     = {"audio/shield_hit.wav", 90},
    [SFX_EXPLOSION_BOSS] = {"audio/explosion_boss.wav", 128},
    [VO_START]           = {"audio/vo_start.ogg", 128},
    [VO_START_REPUBLIC]  = {"audio/vo_start_republic.ogg", 128},
    [VO_JUMP]            = {"audio/vo_jump.ogg", 128},
    [VO_WAVE_INCOMING]   = {"audio/vo_wave_incoming.ogg", 128},
    [VO_WAVE_CLEARED]    = {"audio/vo_wave_cleared.ogg", 128},
    [VO_HIT]             = {"audio/vo_hit.ogg", 128},
    [VO_GUNSHIP]         = {"audio/vo_gunship.ogg", 128},
    [VO_BOMBER]          = {"audio/vo_bomber.ogg", 128},
    [VO_GAME_OVER]       = {"audio/vo_game_over.ogg", 128},
    [VO_BOSS_REPUBLIC]   = {"audio/vo_boss_republic.ogg", 128},
    [VO_BOSS_EMPIRE]     = {"audio/vo_boss_empire.ogg", 128},
    [VO_BOSS_DOWN]       = {"audio/vo_boss_down.ogg", 128},
    [VO_START_JEDI]      = {"audio/vo_start_jedi.ogg", 128},
    [VO_BOSS_SITH]       = {"audio/vo_boss_sith.ogg", 128},
    [VO_VICTORY]         = {"audio/vo_victory.ogg", 128},
    [VO_CHECKPOINT]      = {"audio/vo_checkpoint.ogg", 110},
};

static const char *MUSIC_FILES[MUSIC_COUNT] = {
    NULL, "audio/music_title.ogg", "audio/music_battle_1.ogg", "audio/music_battle_2.ogg",
    "audio/music_battle_3.ogg", "audio/music_victory.ogg",
};

static bool ok;
static bool muted;
static Mix_Chunk *chunks[SFX_COUNT];
static Mix_Music *tracks[MUSIC_COUNT];
static Music current = MUSIC_NONE;
static int pending_voice = -1;

bool audio_init(void)
{
    if (Mix_Init(MIX_INIT_OGG) == 0)
        fprintf(stderr, "Mix_Init: %s (OGG may be unavailable)\n", Mix_GetError());
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) != 0) {
        fprintf(stderr, "No audio: %s\n", Mix_GetError());
        return false;
    }
    Mix_AllocateChannels(32);
    Mix_ReserveChannels(1); /* channel 0 is only for voice lines */

    for (int i = 0; i < SFX_COUNT; i++) {
        chunks[i] = Mix_LoadWAV(asset_path(SFX[i].file));
        if (chunks[i])
            Mix_VolumeChunk(chunks[i], SFX[i].volume);
        else
            fprintf(stderr, "Missing sound %s: %s\n", SFX[i].file, Mix_GetError());
    }
    for (int i = 1; i < MUSIC_COUNT; i++) {
        tracks[i] = Mix_LoadMUS(asset_path(MUSIC_FILES[i]));
        if (!tracks[i])
            fprintf(stderr, "Missing music %s: %s\n", MUSIC_FILES[i], Mix_GetError());
    }
    Mix_VolumeMusic(MUSIC_VOLUME);
    ok = true;
    return true;
}

void audio_quit(void)
{
    if (!ok)
        return;
    Mix_HaltMusic();
    Mix_HaltChannel(-1);
    for (int i = 0; i < SFX_COUNT; i++)
        if (chunks[i])
            Mix_FreeChunk(chunks[i]);
    for (int i = 0; i < MUSIC_COUNT; i++)
        if (tracks[i])
            Mix_FreeMusic(tracks[i]);
    Mix_CloseAudio();
    Mix_Quit();
    ok = false;
}

void audio_play(Sfx s)
{
    if (!ok || muted || !chunks[s])
        return;
    if (s >= VO_START) {
        /* One radio message at a time; keep the newest waiting one. */
        if (Mix_Playing(VOICE_CHANNEL))
            pending_voice = s;
        else
            Mix_PlayChannel(VOICE_CHANNEL, chunks[s], 0);
        return;
    }
    Mix_PlayChannel(-1, chunks[s], 0);
}

void audio_update(void)
{
    if (!ok)
        return;
    bool talking = Mix_Playing(VOICE_CHANNEL);
    if (!talking && pending_voice >= 0) {
        if (!muted && chunks[pending_voice])
            Mix_PlayChannel(VOICE_CHANNEL, chunks[pending_voice], 0);
        pending_voice = -1;
        talking = true;
    }
    Mix_VolumeMusic(muted ? 0 : talking ? MUSIC_DUCKED : MUSIC_VOLUME);
}

void audio_music(Music m)
{
    if (!ok || m == current)
        return;
    current = m;
    if (m == MUSIC_NONE || !tracks[m]) {
        Mix_FadeOutMusic(800);
        return;
    }
    /* The title theme plays once; battle loops repeat forever. */
    Mix_FadeInMusic(tracks[m], m == MUSIC_TITLE ? 0 : -1, 600);
}

void audio_toggle_mute(void)
{
    muted = !muted;
    if (ok && muted)
        Mix_HaltChannel(-1);
}

bool audio_muted(void)
{
    return muted;
}
