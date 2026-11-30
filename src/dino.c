#include "game.h"

void dino_spawn(Game *g, DinoType t, Vec3 pos, int zone) {
    for (int i = 0; i < MAX_DINOS; i++) {
        Dino *d = &g->dinos[i];
        if (d->active) continue;
        memset(d, 0, sizeof(*d));
        d->active     = 1;
        d->type       = t;
        d->pos        = pos;
        d->health     = DINO_HEALTH[t];
        d->max_health = DINO_HEALTH[t];
        d->state      = AI_PATROL;
        d->zone       = zone;
        // Random patrol target near spawn
        d->patrol_target.x = pos.x + ((float)rand()/RAND_MAX - 0.5f) * 20.0f;
        d->patrol_target.z = pos.z + ((float)rand()/RAND_MAX - 0.5f) * 20.0f;
        d->patrol_target.x = CLAMP(d->patrol_target.x, -50.0f, 50.0f);
        d->patrol_target.z = CLAMP(d->patrol_target.z, -50.0f, 50.0f);
        g->dinos_alive++;
        g->dinos_total++;
        return;
    }
}

static void dino_update(Game *g, Dino *d) {
    if (!d->active) return;
    Player *p = &g->player;
    float dt  = g->delta;

    d->anim_timer  += dt * 4.0f;
    d->attack_timer = MAX(0.0f, d->attack_timer - dt);
    d->roam_timer  = MAX(0.0f, d->roam_timer   - dt);

    float dist_to_player = vec3_dist(d->pos, p->pos);
    float sight          = DINO_SIGHT[d->type];

    // ── State transitions ─────────────────────────────────────────
    switch (d->state) {
    case AI_PATROL:
        if (dist_to_player < sight) {
            d->state = AI_CHASE;
        } else if (d->roam_timer <= 0.0f) {
            // Pick new patrol target
            d->patrol_target.x = d->pos.x + ((float)rand()/RAND_MAX - 0.5f) * 16.0f;
            d->patrol_target.z = d->pos.z + ((float)rand()/RAND_MAX - 0.5f) * 16.0f;
            d->patrol_target.x = CLAMP(d->patrol_target.x, -50.0f, 50.0f);
            d->patrol_target.z = CLAMP(d->patrol_target.z, -50.0f, 50.0f);
            d->roam_timer = 3.0f + (float)rand()/RAND_MAX * 4.0f;
        }
        break;

    case AI_CHASE:
        if (dist_to_player <= DINO_ATTACK_R[d->type]) {
            d->state = AI_ATTACK;
        } else if (dist_to_player > sight * 1.5f) {
            d->state = AI_PATROL;  // Lost sight
        }
        break;

    case AI_ATTACK:
        if (dist_to_player > DINO_ATTACK_R[d->type] * 1.3f) {
            d->state = AI_CHASE;
        }
        break;
    }

    // ── State actions ─────────────────────────────────────────────
    Vec3 move = {0,0,0};
    float speed = DINO_SPEED[d->type];

    switch (d->state) {
    case AI_PATROL: {
        Vec3 to_target = vec3_sub(d->patrol_target, d->pos);
        to_target.y = 0;
        float dist = vec3_len(to_target);
        if (dist > 0.5f) {
            Vec3 dir = vec3_norm(to_target);
            move = vec3_scale(dir, speed * 0.5f);  // slower patrol
            d->yaw = atan2f(dir.x, dir.z);
        }
        break;
    }
    case AI_CHASE: {
        Vec3 to_player = vec3_sub(p->pos, d->pos);
        to_player.y = 0;
        Vec3 dir = vec3_norm(to_player);
        move = vec3_scale(dir, speed);
        d->yaw = atan2f(dir.x, dir.z);
        break;
    }
    case AI_ATTACK: {
        // Face player, try to maintain attack distance
        Vec3 to_player = vec3_sub(p->pos, d->pos);
        to_player.y = 0;
        float dist = vec3_len(to_player);
        Vec3 dir   = vec3_norm(to_player);
        d->yaw     = atan2f(dir.x, dir.z);
        // Creep a little to stay in range
        if (dist < DINO_ATTACK_R[d->type] * 0.7f) {
            move = vec3_scale(dir, -speed * 0.3f);
        } else {
            move = vec3_scale(dir, speed * 0.5f);
        }
        break;
    }
    }

    // Apply movement
    Vec3 new_pos = vec3_add(d->pos, move);
    new_pos.y    = 0.0f;
    new_pos.x    = CLAMP(new_pos.x, -55.0f, 55.0f);
    new_pos.z    = CLAMP(new_pos.z, -55.0f, 55.0f);
    d->pos       = new_pos;

    // Simple dino-dino separation
    for (int j = 0; j < MAX_DINOS; j++) {
        Dino *other = &g->dinos[j];
        if (!other->active || other == d) continue;
        Vec3 diff = vec3_sub(d->pos, other->pos);
        diff.y = 0;
        float dist = vec3_len(diff);
        float min_dist = (DINO_SCALE[d->type] + DINO_SCALE[other->type]) * 0.5f;
        if (dist < min_dist && dist > 0.001f) {
            Vec3 push = vec3_scale(vec3_norm(diff), (min_dist - dist) * 0.5f);
            d->pos     = vec3_add(d->pos, push);
            other->pos = vec3_sub(other->pos, push);
        }
    }
}

void dino_update_all(Game *g) {
    for (int i = 0; i < MAX_DINOS; i++) {
        dino_update(g, &g->dinos[i]);
    }
}
