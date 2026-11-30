#include "game.h"

int col_sphere_sphere(Vec3 a, float ra, Vec3 b, float rb) {
    return vec3_dist(a, b) < (ra + rb);
}

Vec3 col_slide(Vec3 pos, Vec3 move, Prop *props, int count, float radius) {
    Vec3 new_pos = vec3_add(pos, move);

    for (int i = 0; i < count; i++) {
        if (props[i].scale == 0.0f) continue;  // empty slot
        Vec3 prop_pos = props[i].pos;
        float prop_r  = props[i].scale * 0.4f;
        float total_r = radius + prop_r;

        Vec3 diff = vec3_sub(new_pos, prop_pos);
        diff.y = 0;  // 2D collision
        float dist = vec3_len(diff);

        if (dist < total_r && dist > 0.001f) {
            Vec3 push = vec3_scale(vec3_norm(diff), total_r - dist);
            new_pos   = vec3_add(new_pos, push);
        }
    }
    return new_pos;
}
