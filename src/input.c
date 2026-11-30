#include "game.h"
#include <psp2/ctrl.h>

#define DEAD_ZONE    30
#define ANALOG_SCALE 0.003f
#define MOVE_SPEED   2.5f

static SceCtrlData pad, old_pad;

void input_update(Game *g) {
    old_pad = pad;
    sceCtrlReadBufferPositive(0, &pad, 1);

    // Title screen handled in main.c

    // ── Dead / Win screen ────────────────────────────────────────
    if (g->state == GS_DEAD || g->state == GS_WIN) {
        if ((pad.buttons & SCE_CTRL_CROSS) && !(old_pad.buttons & SCE_CTRL_CROSS)) {
            // Restart
            memset(g->dinos, 0, sizeof(g->dinos));
            memset(g->bullets, 0, sizeof(g->bullets));
            memset(g->pickups, 0, sizeof(g->pickups));
            player_init(&g->player);
            g->current_zone = 0;
            g->dinos_alive = 0;
            world_gen(g, 0);
            world_populate_dinos(g, 0);
            g->state = GS_PLAYING;
        }
        return;
    }

    // ── Pause toggle ─────────────────────────────────────────────
    if ((pad.buttons & SCE_CTRL_START) && !(old_pad.buttons & SCE_CTRL_START)) {
        g->state = (g->state == GS_PLAYING) ? GS_PAUSED : GS_PLAYING;
        return;
    }
    if (g->state != GS_PLAYING) return;

    Player *p = &g->player;

    // ── Right stick → look ───────────────────────────────────────
    int rx = (int)pad.rx - 128;
    int ry = (int)pad.ry - 128;
    if (abs(rx) > DEAD_ZONE) p->yaw   -= rx * 0.0012f;
    if (abs(ry) > DEAD_ZONE) p->pitch += ry * 0.001f;
    p->pitch = CLAMP(p->pitch, DEG2RAD(-60.0f), DEG2RAD(60.0f));

    // ── Left stick → move ────────────────────────────────────────
    int lx = (int)pad.lx - 128;
    int ly = (int)pad.ly - 128;
    Vec3 move = {0,0,0};
    if (abs(lx) > DEAD_ZONE || abs(ly) > DEAD_ZONE) {
        float fx = (float)lx / 128.0f;
        float fy = (float)ly / 128.0f;
        // Forward direction (ignore pitch for movement)
        float fw_x = -sinf(p->yaw);
        float fw_z = -cosf(p->yaw);
        float rt_x =  cosf(p->yaw);
        float rt_z = -sinf(p->yaw);
        move.x = fw_x * (-fy) + rt_x * fx;
        move.z = fw_z * (-fy) + rt_z * fx;
        float spd = MOVE_SPEED * g->delta;
        move = vec3_scale(vec3_norm(move), spd);
    }

    Vec3 new_pos = vec3_add(p->pos, move);

    // World boundary
    new_pos.x = CLAMP(new_pos.x, -55.0f, 55.0f);
    new_pos.z = CLAMP(new_pos.z, -55.0f, 55.0f);
    new_pos.y = 0.0f;
    p->pos    = new_pos;

    // ── D-pad → weapon switch ────────────────────────────────────
    if ((pad.buttons & SCE_CTRL_LEFT) && !(old_pad.buttons & SCE_CTRL_LEFT)) {
        int w = (int)p->current_weapon;
        do { w = (w + WPN_COUNT - 1) % WPN_COUNT; } while (!p->has_weapon[w] && w != p->current_weapon);
        p->current_weapon = w;
    }
    if ((pad.buttons & SCE_CTRL_RIGHT) && !(old_pad.buttons & SCE_CTRL_RIGHT)) {
        int w = (int)p->current_weapon;
        do { w = (w + 1) % WPN_COUNT; } while (!p->has_weapon[w] && w != p->current_weapon);
        p->current_weapon = w;
    }

    // ── R1 / Square → shoot ──────────────────────────────────────
    if ((pad.buttons & SCE_CTRL_R1) || (pad.buttons & SCE_CTRL_SQUARE)) {
        player_shoot(g);
    }

    // ── Weapon pickup (auto when close) ──────────────────────────
    for (int i = 0; i < MAX_WEAPONS; i++) {
        WeaponPickup *wp = &g->pickups[i];
        if (!wp->active) continue;
        if (vec3_dist(p->pos, wp->pos) < 1.5f) {
            p->has_weapon[wp->type] = 1;
            p->ammo[wp->type] += wp->ammo;
            if (p->ammo[wp->type] > WPN_AMMO_MAX[wp->type])
                p->ammo[wp->type] = WPN_AMMO_MAX[wp->type];
            p->current_weapon = wp->type;
            wp->active = 0;
        }
    }
}
