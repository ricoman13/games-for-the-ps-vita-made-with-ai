#include "game.h"
#include <psp2/kernel/processmgr.h>
#include <psp2/sysmodule.h>
#include <stdlib.h>
#include <string.h>

void game_init(Game *g) {
    render_init();
    mesh_gen_raptor(&g->mesh_dino[DINO_RAPTOR]);
    mesh_gen_trex(&g->mesh_dino[DINO_TREX]);
    mesh_gen_trice(&g->mesh_dino[DINO_TRICE]);
    mesh_gen_pistol(&g->mesh_weapon[WPN_PISTOL]);
    mesh_gen_rifle(&g->mesh_weapon[WPN_RIFLE]);
    mesh_gen_shotgun(&g->mesh_weapon[WPN_SHOTGUN]);
    mesh_gen_mg(&g->mesh_weapon[WPN_MG]);
    mesh_gen_tree(&g->mesh_tree);
    mesh_gen_rock(&g->mesh_rock);
    mesh_gen_ground(&g->mesh_ground);
    g->tex_ground = tex_gen_ground();
    g->tex_dino   = tex_gen_dino();
    g->tex_weapon = tex_gen_weapon();
    g->tex_hud    = tex_gen_hud();
    player_init(&g->player);
    g->state = GS_PLAYING;
    world_gen(g, 0);
    world_populate_dinos(g, 0);
}

void game_update(Game *g) {
    if (g->state == GS_PLAYING) {
        player_update(g);
        dino_update_all(g);
        for (int i = 0; i < MAX_BULLETS; i++) {
            Bullet *b = &g->bullets[i];
            if (!b->active) continue;
            b->pos = vec3_add(b->pos, vec3_scale(b->vel, g->delta));
            if (fabsf(b->pos.x) > 60.0f || fabsf(b->pos.z) > 60.0f) { b->active = 0; continue; }
            for (int d = 0; d < MAX_DINOS; d++) {
                Dino *dn = &g->dinos[d];
                if (!dn->active) continue;
                float r = DINO_SCALE[dn->type] * 0.8f;
                if (vec3_dist(b->pos, dn->pos) < r) {
                    dn->health -= b->damage;
                    b->active = 0;
                    if (dn->health <= 0.0f) { dn->active = 0; g->dinos_alive--; }
                    break;
                }
            }
        }
        if (g->dinos_alive == 0) {
            g->zone_clear_timer += g->delta;
            if (g->zone_clear_timer > 2.0f) {
                g->zone_clear_timer = 0.0f;
                g->current_zone++;
                if (g->current_zone >= NUM_ZONES) {
                    g->state = GS_WIN;
                } else {
                    world_gen(g, g->current_zone);
                    world_populate_dinos(g, g->current_zone);
                    g->player.pos = (Vec3){0.0f, 0.0f, 0.0f};
                }
            }
        }
        if (g->player.health <= 0.0f && !g->player.dead) {
            g->player.dead = 1;
            g->state = GS_DEAD;
        }
    }
}

void game_render(Game *g) { render_frame(g); }

void game_free(Game *g) {
    if (g->tex_ground) glDeleteTextures(1, &g->tex_ground);
    if (g->tex_dino)   glDeleteTextures(1, &g->tex_dino);
    if (g->tex_weapon) glDeleteTextures(1, &g->tex_weapon);
    if (g->tex_hud)    glDeleteTextures(1, &g->tex_hud);
}

int main(void) {
    sceSysmoduleLoadModule(SCE_SYSMODULE_SHACCCG);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    vglInitExtended(0, 960, 544, 25165824, SCE_GXM_MULTISAMPLE_NONE);

    Game *g = (Game*)malloc(sizeof(Game));
    memset(g, 0, sizeof(Game));
    game_init(g);

    SceCtrlData pad, old_pad;
    memset(&old_pad, 0, sizeof(old_pad));
    uint64_t last_tick = sceKernelGetProcessTimeWide();

    while(1) {
        uint64_t now = sceKernelGetProcessTimeWide();
        g->delta = (float)(now - last_tick) / 1000000.0f;
        last_tick = now;
        if (g->delta > 0.05f) g->delta = 0.05f;
        g->time += g->delta;

        input_update(g);
        game_update(g);
        game_render(g);
        vglSwapBuffers(GL_FALSE);

        sceCtrlPeekBufferPositive(0, &pad, 1);
        if ((pad.buttons & SCE_CTRL_SELECT) && !(old_pad.buttons & SCE_CTRL_SELECT)) break;
        old_pad = pad;
    }

    game_free(g);
    sceKernelExitProcess(0);
    return 0;
}
