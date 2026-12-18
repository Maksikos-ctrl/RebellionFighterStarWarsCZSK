#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

typedef enum {
    SFX_LASER_PLAYER,
    SFX_LASER_ENEMY,
    SFX_LASER_HEAVY,
    SFX_EXPLOSION,
    SFX_EXPLOSION_BIG,
    SFX_HIT,
    SFX_HURT,
    SFX_MENU_MOVE,
    SFX_MENU_SELECT,
    SFX_ALARM,
    SFX_WHOOSH,
    SFX_POWERUP,
    SFX_SHIELD_HIT,
    SFX_EXPLOSION_BOSS,
    /* Radio voice lines: played one at a time on their own channel. */
    VO_START,
    VO_START_REPUBLIC,
    VO_JUMP,
    VO_WAVE_INCOMING,
    VO_WAVE_CLEARED,
    VO_HIT,
    VO_GUNSHIP,
    VO_BOMBER,
    VO_GAME_OVER,
    VO_BOSS_REPUBLIC,
    VO_BOSS_EMPIRE,
    VO_BOSS_DOWN,
    VO_START_JEDI,
    VO_BOSS_SITH,
    VO_VICTORY,
    VO_CHECKPOINT,
    SFX_COUNT
} Sfx;

typedef enum {
    MUSIC_NONE,
    MUSIC_TITLE,
    MUSIC_BATTLE_1,
    MUSIC_BATTLE_2,
    MUSIC_BATTLE_3,
    MUSIC_VICTORY,
    MUSIC_COUNT
} Music;

/* Audio is optional: if the device or a file is missing the game runs silently. */
bool audio_init(void);
void audio_quit(void);
void audio_update(void);

void audio_play(Sfx s);
void audio_music(Music m);
void audio_toggle_mute(void);
bool audio_muted(void);

#endif
