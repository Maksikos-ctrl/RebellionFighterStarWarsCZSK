#include "era.h"

#define WHITE {255, 255, 255, 255}

const AbilityInfo ABILITIES[ABILITY_COUNT] = {
    [ABILITY_MISSILES]   = {"MISSILE VOLLEY", "6 homing missiles", 9.0f, 0},
    [ABILITY_FORCE_PUSH] = {"FORCE PUSH", "Shockwave clears lasers and fighters", 12.0f, 0},
    [ABILITY_OVERDRIVE]  = {"OVERDRIVE", "Triple fire rate for 5 s", 12.0f, 5.0f},
    [ABILITY_SLOW_TIME]  = {"FORCE FOCUS", "Enemies slow down for 5 s", 14.0f, 5.0f},
    [ABILITY_WINGMEN]    = {"CALL WINGMEN", "Two allies fly with you for 9 s", 16.0f, 9.0f},
};

const Era ERAS[ERA_COUNT] = {
    {
        .title = "THE CLONE WARS",
        .sides = "Republic vs. Droid Armada",
        .blurb = "Republic fighter vs. droid swarms",
        .player_ship = SHIP_REPUBLIC,
        .engine = {90, 170, 255, 255},
        .player_laser = {70, 140, 255, 255},
        .enemy_laser = {255, 60, 40, 255},
        .heavy_laser = {255, 150, 40, 255},
        .enemy_ship = {
            [ENEMY_DIVER] = SHIP_DROID_FIGHTER,
            [ENEMY_WEAVER] = SHIP_DROID_FIGHTER,
            [ENEMY_INTERCEPTOR] = SHIP_DROID_FIGHTER,
            [ENEMY_GUNNER] = SHIP_DROID_GUNSHIP,
            [ENEMY_BOMBER] = SHIP_DROID_BOMBER,
        },
        .enemy_tint = {
            [ENEMY_DIVER] = WHITE,
            [ENEMY_WEAVER] = {170, 190, 255, 255},
            [ENEMY_INTERCEPTOR] = {255, 220, 150, 255},
            [ENEMY_GUNNER] = WHITE,
            [ENEMY_BOMBER] = WHITE,
        },
        .music_a = MUSIC_BATTLE_2,
        .music_b = MUSIC_BATTLE_1,
        .vo_start = VO_START_REPUBLIC,
        .pilots = {
            {"CAPTAIN VARRO", "Clone squadron leader", PORTRAIT_VARRO, 1.0f, 1.0f, 6, ABILITY_MISSILES},
            {"AELA VENN", "Jedi Knight", PORTRAIT_AELA, 1.1f, 0.9f, 4, ABILITY_FORCE_PUSH},
            {"DAX MORREL", "Republic test pilot", PORTRAIT_DAX, 1.2f, 1.15f, 4, ABILITY_OVERDRIVE},
        },
        .boss_ship = SHIP_BOSS_CARRIER,
        .boss_name = "DROID CARRIER",
        .boss_width = 520,
        .boss_aspect = 300.0f / 520.0f,
        .boss_gun_x = 0.4f,
        .vo_boss = VO_BOSS_REPUBLIC,
        .victory_line = "THE DROID ARMADA IS BROKEN",
        .hero_title = "HERO OF THE REPUBLIC",
        .epilogue =
            "EPILOGUE\n\n"
            "The droid carrier burns over the foundry world, "
            "and with it the last hope of the Separatist armada.\n\n"
            "Across three worlds the Republic squadrons held the line. "
            "The cloning halls of Kelmara are safe, the dunes of Tarrak are quiet, "
            "and the foundries of Vorn will build no more war machines.\n\n"
            "As the fleet returns home in triumph, "
            "one pilot is called before the Senate to be honoured. "
            "But in the shadows, a darker storm is already gathering...",
        .ribbon = {{200, 40, 40, 255}, {240, 240, 240, 255}},
        .locations = {
            {"DESERT WORLD TARRAK", "The droid armada lands on the dunes", LOC_DESERT, 0.78f, 0.59f},
            {"OCEAN WORLD KELMARA", "Defend the cloning facilities", LOC_OCEAN, 0.22f, 0.56f},
            {"FOUNDRY OF VORN", "Strike the droid factories over the lava fields", LOC_FOUNDRY, 0.7f, 0.63f},
        },
    },
    {
        .title = "AGE OF THE EMPIRE",
        .sides = "Rebel Alliance vs. Galactic Empire",
        .blurb = "Break the imperial blockade",
        .player_ship = SHIP_XWING,
        .engine = {255, 120, 60, 255},
        .player_laser = {255, 50, 40, 255},
        .enemy_laser = {90, 255, 100, 255},
        .heavy_laser = {255, 150, 40, 255},
        .enemy_ship = {
            [ENEMY_DIVER] = SHIP_TIE,
            [ENEMY_WEAVER] = SHIP_TIE,
            [ENEMY_INTERCEPTOR] = SHIP_TIE,
            [ENEMY_GUNNER] = SHIP_TIE,
            [ENEMY_BOMBER] = SHIP_IMPERIAL_BOMBER,
        },
        .enemy_tint = {
            [ENEMY_DIVER] = WHITE,
            [ENEMY_WEAVER] = {180, 210, 255, 255},
            [ENEMY_INTERCEPTOR] = {255, 245, 180, 255},
            [ENEMY_GUNNER] = {255, 180, 180, 255},
            [ENEMY_BOMBER] = WHITE,
        },
        .music_a = MUSIC_BATTLE_1,
        .music_b = MUSIC_BATTLE_2,
        .vo_start = VO_START,
        .pilots = {
            {"KAEL STARROW", "Farm-boy ace with the Force", PORTRAIT_KAEL, 1.1f, 1.0f, 6, ABILITY_SLOW_TIME},
            {"JESSA VORNE", "Smuggler turned rebel", PORTRAIT_JESSA, 1.25f, 1.05f, 4, ABILITY_OVERDRIVE},
            {"LIRA THANE", "Rebel wing commander", PORTRAIT_LIRA, 0.95f, 1.0f, 8, ABILITY_WINGMEN},
        },
        .boss_ship = SHIP_BOSS_DREADNOUGHT,
        .boss_name = "IMPERIAL DREADNOUGHT",
        .boss_width = 270,
        .boss_aspect = 520.0f / 380.0f,
        .boss_gun_x = 0.28f,
        .vo_boss = VO_BOSS_EMPIRE,
        .victory_line = "THE BLOCKADE IS SHATTERED",
        .hero_title = "HERO OF THE REBELLION",
        .epilogue =
            "EPILOGUE\n\n"
            "The imperial dreadnought breaks apart over the staging moon, "
            "and the blockade of the outer systems collapses.\n\n"
            "Thanks to one daring pilot, "
            "the rebel fleet slips into hyperspace and escapes the grip of the Empire. "
            "Word of the victory spreads from world to world, "
            "and everywhere people dare to hope again.\n\n"
            "The war is far from over. "
            "But tonight, at a hidden rebel base, a hero receives a medal, "
            "and the Rebellion is stronger than ever...",
        .ribbon = {{230, 170, 40, 255}, {40, 90, 200, 255}},
        .locations = {
            {"ICE PLANET HOSKA", "Cover the evacuation of the rebel base", LOC_ICE, 0.25f, 0.59f},
            {"GAS GIANT YAVREN", "Hide the fleet in the storm bands", LOC_FOREST, 0.72f, 0.52f},
            {"IMPERIAL STAGING MOON", "Hit the Empire where it gathers its fleet", LOC_IMPERIAL, 0.3f, 0.56f},
        },
    },
    {
        .title = "THE OLD REPUBLIC",
        .sides = "Jedi Order vs. Sith Empire",
        .blurb = "Ancient war of light and dark",
        .player_ship = SHIP_JEDI_FIGHTER,
        .engine = {255, 200, 90, 255},
        .player_laser = {255, 210, 70, 255},
        .enemy_laser = {200, 70, 255, 255},
        .heavy_laser = {255, 40, 60, 255},
        .enemy_ship = {
            [ENEMY_DIVER] = SHIP_SITH_FIGHTER,
            [ENEMY_WEAVER] = SHIP_SITH_FIGHTER,
            [ENEMY_INTERCEPTOR] = SHIP_SITH_FIGHTER,
            [ENEMY_GUNNER] = SHIP_SITH_GUNSHIP,
            [ENEMY_BOMBER] = SHIP_SITH_BOMBER,
        },
        .enemy_tint = {
            [ENEMY_DIVER] = WHITE,
            [ENEMY_WEAVER] = {200, 170, 255, 255},
            [ENEMY_INTERCEPTOR] = {255, 170, 170, 255},
            [ENEMY_GUNNER] = WHITE,
            [ENEMY_BOMBER] = WHITE,
        },
        .music_a = MUSIC_BATTLE_3,
        .music_b = MUSIC_BATTLE_2,
        .vo_start = VO_START_JEDI,
        .pilots = {
            {"MASTER OREN KASS", "Jedi Master", PORTRAIT_OREN, 0.95f, 1.0f, 6, ABILITY_FORCE_PUSH},
            {"NYLA VES", "Jedi Shadow", PORTRAIT_NYLA, 1.2f, 1.0f, 4, ABILITY_SLOW_TIME},
            {"TOMAS HALE", "Republic trooper pilot", PORTRAIT_TOMAS, 1.0f, 1.1f, 8, ABILITY_MISSILES},
        },
        .boss_ship = SHIP_BOSS_SITH_WARSHIP,
        .boss_name = "SITH WARSHIP",
        .boss_width = 440,
        .boss_aspect = 360.0f / 460.0f,
        .boss_gun_x = 0.36f,
        .vo_boss = VO_BOSS_SITH,
        .victory_line = "THE SITH ARE DRIVEN BACK",
        .hero_title = "CHAMPION OF THE JEDI ORDER",
        .epilogue =
            "EPILOGUE\n\n"
            "The Sith warship falls into the ancient tombs of Kordrath, "
            "and the dark armada scatters across the stars.\n\n"
            "The temple of Ossara stands, the crystal caves of Ilun are free, "
            "and the Sith stronghold is sealed once more.\n\n"
            "The Jedi Council gathers to honour the pilot who turned the tide. "
            "For a thousand generations, the Republic will remember this day...",
        .ribbon = {{40, 120, 220, 255}, {230, 200, 120, 255}},
        .locations = {
            {"TEMPLE WORLD OSSARA", "Protect the Jedi temple in the jungle", LOC_JUNGLE, 0.75f, 0.56f},
            {"CRYSTAL CAVES OF ILUN", "Guard the crystal mines from raiders", LOC_CRYSTAL, 0.25f, 0.56f},
            {"SITH TOMB WORLD KORDRATH", "Strike the Sith at their ancient stronghold", LOC_TOMB, 0.7f, 0.59f},
        },
    },
};
