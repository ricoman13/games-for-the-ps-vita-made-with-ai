#include "game.h"

// Zone dino configs: [zone][dino_type] = count
static const int ZONE_DINOS[NUM_ZONES][DINO_COUNT] = {
    { 4, 0, 2 },   // Zone 0: 4 raptors, 0 T-Rex, 2 trice  (easy jungle)
    { 6, 1, 3 },   // Zone 1: 6 raptors, 1 T-Rex, 3 trice  (dense jungle)
    { 8, 2, 4 },   // Zone 2: 8 raptors, 2 T-Rex, 4 trice  (ruins clearing)
};

// Weapon drops per zone
static const WeaponType ZONE_DROPS[NUM_ZONES][3] = {
    { WPN_PISTOL,  WPN_RIFLE,   WPN_MG      },
    { WPN_RIFLE,   WPN_SHOTGUN, WPN_MG      },
    { WPN_SHOTGUN, WPN_MG,      WPN_MG      },
};

void world_gen(Game *g, int zone) {
    srand(zone * 12345 + 7);

    // Clear existing props
    memset(g->trees, 0, sizeof(g->trees));
    memset(g->rocks, 0, sizeof(g->rocks));
    memset(g->pickups, 0, sizeof(g->pickups));

    // Trees
    for (int i = 0; i < MAX_TREES; i++) {
        float x, z;
        // Avoid spawn area
        do {
            x = ((float)rand()/RAND_MAX - 0.5f) * 100.0f;
            z = ((float)rand()/RAND_MAX - 0.5f) * 100.0f;
        } while (fabsf(x) < 4.0f && fabsf(z) < 4.0f);

        g->trees[i].pos   = (Vec3){x, 0, z};
        g->trees[i].scale = 0.8f + (float)rand()/RAND_MAX * 0.8f;
        g->trees[i].type  = rand() % 2;
    }

    // Rocks
    for (int i = 0; i < MAX_ROCKS; i++) {
        float x = ((float)rand()/RAND_MAX - 0.5f) * 100.0f;
        float z = ((float)rand()/RAND_MAX - 0.5f) * 100.0f;
        g->rocks[i].pos   = (Vec3){x, 0, z};
        g->rocks[i].scale = 0.4f + (float)rand()/RAND_MAX * 0.6f;
    }

    // Weapon pickups
    for (int i = 0; i < 3; i++) {
        WeaponPickup *wp = &g->pickups[i];
        wp->active = 1;
        wp->type   = ZONE_DROPS[zone][i];
        wp->ammo   = WPN_AMMO_MAX[wp->type];
        // Scatter around the map
        wp->pos.x  = ((float)rand()/RAND_MAX - 0.5f) * 60.0f;
        wp->pos.y  = 0.3f;
        wp->pos.z  = ((float)rand()/RAND_MAX - 0.5f) * 60.0f;
    }
}

void world_populate_dinos(Game *g, int zone) {
    memset(g->dinos,  0, sizeof(g->dinos));
    memset(g->bullets,0, sizeof(g->bullets));
    g->dinos_alive = 0;
    g->dinos_total = 0;

    for (int t = 0; t < DINO_COUNT; t++) {
        int count = ZONE_DINOS[zone][t];
        for (int i = 0; i < count; i++) {
            float angle = (float)rand()/RAND_MAX * 2.0f * PI;
            float dist  = 15.0f + (float)rand()/RAND_MAX * 30.0f;
            Vec3 pos    = {
                cosf(angle) * dist,
                0.0f,
                sinf(angle) * dist
            };
            dino_spawn(g, (DinoType)t, pos, zone);
        }
    }
}
