#include "era.h"

#define WHITE {255, 255, 255, 255}

const Era ERAS[ERA_COUNT] = {
    {
        .title = "THE CLONE WARS",
        .sides = "Republic vs. Droid Armada",
        .blurb = "Fly a Republic starfighter against endless droid swarms.",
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
        .locations = {
            {"DESERT WORLD TARRAK", "The droid armada lands on the dunes", LOC_DESERT, 0.78f, 0.59f},
            {"OCEAN WORLD KELMARA", "Defend the cloning facilities", LOC_OCEAN, 0.22f, 0.56f},
            {"FOUNDRY OF VORN", "Strike the droid factories over the lava fields", LOC_FOUNDRY, 0.7f, 0.63f},
        },
    },
    {
        .title = "AGE OF THE EMPIRE",
        .sides = "Rebel Alliance vs. Galactic Empire",
        .blurb = "Break the imperial blockade in a rebel fighter.",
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
        .locations = {
            {"ICE PLANET HOSKA", "Cover the evacuation of the rebel base", LOC_ICE, 0.25f, 0.59f},
            {"GAS GIANT YAVREN", "Hide the fleet in the storm bands", LOC_FOREST, 0.72f, 0.52f},
            {"IMPERIAL STAGING MOON", "Hit the Empire where it gathers its fleet", LOC_IMPERIAL, 0.3f, 0.56f},
        },
    },
};
