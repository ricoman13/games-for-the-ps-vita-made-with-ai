#include "game.h"

void player_init(Player *p) {
    memset(p, 0, sizeof(*p));
    p->pos         = (Vec3){0.0f, 0.0f, 5.0f};
    p->yaw         = 0.0f;
    p->pitch       = 0.0f;
    p->health      = 100.0f;
    p->max_health  = 100.0f;
    p->dead        = 0;
    p->has_weapon[WPN_PISTOL] = 1;
    p->ammo[WPN_PISTOL]       = 30;
    p->current_weapon         = WPN_PISTOL;
}

void player_update(Game *g) {
    Player *p = &g->player;
    if (p->dead) return;

    p->fire_timer -= g->delta;
    if (p->fire_timer < 0.0f) p->fire_timer = 0.0f;

    p->bob_timer += g->delta * 6.0f;

    if (p->hurt_flash > 0.0f) p->hurt_flash -= g->delta * 2.0f;
    if (p->hurt_flash < 0.0f) p->hurt_flash = 0.0f;

    // Dino melee damage
    for (int i = 0; i < MAX_DINOS; i++) {
        Dino *d = &g->dinos[i];
        if (!d->active) continue;
        float r = DINO_ATTACK_R[d->type];
        if (d->state == AI_ATTACK && vec3_dist(p->pos, d->pos) < r) {
            if (d->attack_timer <= 0.0f) {
                p->health -= DINO_DAMAGE[d->type];
                p->hurt_flash = 1.0f;
                d->attack_timer = 1.2f;
                if (p->health <= 0.0f) {
                    p->health = 0.0f;
                    p->dead   = 1;
                }
            }
        }
    }
}

void player_shoot(Game *g) {
    Player *p = &g->player;
    if (p->dead) return;
    if (p->fire_timer > 0.0f) return;
    if (!p->has_weapon[p->current_weapon]) return;
    if (p->ammo[p->current_weapon] <= 0) return;

    WeaponType wt = p->current_weapon;
    p->ammo[wt]--;
    p->fire_timer = WPN_FIRE_RATE[wt];

    int pellets = WPN_PELLETS[wt];
    float dmg   = WPN_DAMAGE[wt];

    for (int i = 0; i < pellets; i++) {
        // Find free bullet slot
        int slot = -1;
        for (int j = 0; j < MAX_BULLETS; j++) {
            if (!g->bullets[j].active) { slot = j; break; }
        }
        if (slot < 0) break;

        Bullet *b = &g->bullets[slot];
        b->active = 1;
        b->pos    = (Vec3){ p->pos.x, 0.6f, p->pos.z };
        b->damage = dmg;

        // Direction from camera
        float spread_h = 0.0f, spread_v = 0.0f;
        if (pellets > 1) {
            spread_h = ((float)rand()/RAND_MAX - 0.5f) * DEG2RAD(8.0f);
            spread_v = ((float)rand()/RAND_MAX - 0.5f) * DEG2RAD(8.0f);
        }
        float yaw_f   = p->yaw   + spread_h;
        float pitch_f = p->pitch + spread_v;
        float speed   = 40.0f;
        b->vel.x = -sinf(yaw_f) * cosf(pitch_f) * speed;
        b->vel.y =  sinf(pitch_f) * speed;
        b->vel.z = -cosf(yaw_f) * cosf(pitch_f) * speed;
    }
}
