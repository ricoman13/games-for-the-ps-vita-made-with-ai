#include "game.h"
#include <stdio.h>

// ─── OBJ loader ────────────────────────────────────────────────────────────
int mesh_load_obj(Mesh *m, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;

    float tmp_v[MAX_VERTS*3];
    float tmp_n[MAX_VERTS*3];
    float tmp_uv[MAX_VERTS*2];
    int   vi=0, ni=0, uvi=0;
    int   out_v=0, out_i=0;

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (line[0]=='v' && line[1]==' ') {
            sscanf(line+2, "%f %f %f", &tmp_v[vi], &tmp_v[vi+1], &tmp_v[vi+2]);
            vi += 3;
        } else if (line[0]=='v' && line[1]=='n') {
            sscanf(line+3, "%f %f %f", &tmp_n[ni], &tmp_n[ni+1], &tmp_n[ni+2]);
            ni += 3;
        } else if (line[0]=='v' && line[1]=='t') {
            sscanf(line+3, "%f %f", &tmp_uv[uvi], &tmp_uv[uvi+1]);
            uvi += 2;
        } else if (line[0]=='f') {
            // Parse face (triangles, quads)
            int v_idx[4]={0}, uv_idx[4]={0}, n_idx[4]={0};
            int count = 0;
            char *p = line+2;
            while (*p && *p!='\n' && count < 4) {
                int vi2=0, uvi2=0, ni2=0;
                if (sscanf(p, "%d/%d/%d", &vi2, &uvi2, &ni2)==3) {
                } else if (sscanf(p, "%d//%d", &vi2, &ni2)==2) {
                    uvi2=1;
                } else if (sscanf(p, "%d/%d", &vi2, &uvi2)==2) {
                    ni2=1;
                } else {
                    sscanf(p, "%d", &vi2);
                }
                v_idx[count]=vi2-1; uv_idx[count]=uvi2-1; n_idx[count]=ni2-1;
                count++;
                while (*p && *p!=' ' && *p!='\n') p++;
                while (*p==' ') p++;
            }

            // Triangulate
            int tris = count - 2;
            for (int t = 0; t < tris && out_v+3<=MAX_VERTS; t++) {
                int idx[3] = {0, t+1, t+2};
                for (int k=0;k<3;k++) {
                    int vi2  = v_idx[idx[k]];
                    int uvi2 = uv_idx[idx[k]];
                    int ni2  = n_idx[idx[k]];
                    m->verts[out_v*3+0] = tmp_v[vi2*3+0];
                    m->verts[out_v*3+1] = tmp_v[vi2*3+1];
                    m->verts[out_v*3+2] = tmp_v[vi2*3+2];
                    m->normals[out_v*3+0] = (ni2>=0&&ni>0) ? tmp_n[ni2*3+0] : 0;
                    m->normals[out_v*3+1] = (ni2>=0&&ni>0) ? tmp_n[ni2*3+1] : 1;
                    m->normals[out_v*3+2] = (ni2>=0&&ni>0) ? tmp_n[ni2*3+2] : 0;
                    m->uvs[out_v*2+0] = (uvi2>=0&&uvi>0) ? tmp_uv[uvi2*2+0] : 0;
                    m->uvs[out_v*2+1] = (uvi2>=0&&uvi>0) ? tmp_uv[uvi2*2+1] : 0;
                    m->indices[out_i++] = out_v;
                    out_v++;
                }
            }
        }
    }
    fclose(f);
    m->vert_count  = out_v;
    m->index_count = out_i;
    return out_v > 0;
}

// ─── Helper: add a box to mesh (8 verts, 12 tris) ──────────────────────────
static void add_box(Mesh *m, float cx, float cy, float cz,
                    float sx, float sy, float sz) {
    float x0=cx-sx*0.5f, x1=cx+sx*0.5f;
    float y0=cy,         y1=cy+sy;
    float z0=cz-sz*0.5f, z1=cz+sz*0.5f;
    int b = m->vert_count;

    // 8 verts
    float verts[][3] = {
        {x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},
        {x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}
    };
    float uvs[][2]   = {
        {0,0},{1,0},{1,1},{0,1},
        {0,0},{1,0},{1,1},{0,1}
    };
    for (int i=0;i<8;i++) {
        m->verts[  (b+i)*3+0] = verts[i][0];
        m->verts[  (b+i)*3+1] = verts[i][1];
        m->verts[  (b+i)*3+2] = verts[i][2];
        m->normals[(b+i)*3+0] = 0;
        m->normals[(b+i)*3+1] = 1;
        m->normals[(b+i)*3+2] = 0;
        m->uvs[(b+i)*2+0] = uvs[i][0];
        m->uvs[(b+i)*2+1] = uvs[i][1];
    }
    // 12 triangles (6 faces * 2)
    unsigned short faces[][3] = {
        {0,1,2},{0,2,3},  // front
        {5,4,7},{5,7,6},  // back
        {4,0,3},{4,3,7},  // left
        {1,5,6},{1,6,2},  // right
        {3,2,6},{3,6,7},  // top
        {4,5,1},{4,1,0},  // bottom
    };
    int ii = m->index_count;
    for (int i=0;i<12;i++) {
        m->indices[ii++] = b+faces[i][0];
        m->indices[ii++] = b+faces[i][1];
        m->indices[ii++] = b+faces[i][2];
    }
    m->vert_count  += 8;
    m->index_count += 36;
}

// ─── Raptor ────────────────────────────────────────────────────────────────
void mesh_gen_raptor(Mesh *m) {
    memset(m, 0, sizeof(*m));
    add_box(m,  0.00f, 0.8f, 0.0f,  0.35f, 0.45f, 0.60f); // body
    add_box(m,  0.00f, 1.2f, 0.2f,  0.28f, 0.30f, 0.35f); // neck
    add_box(m,  0.00f, 1.5f, 0.45f, 0.22f, 0.22f, 0.35f); // head
    add_box(m,  0.00f, 0.5f,-0.4f,  0.12f, 0.60f, 0.12f); // tail
    add_box(m, -0.22f, 0.0f, 0.1f,  0.14f, 0.85f, 0.14f); // leg L
    add_box(m,  0.22f, 0.0f, 0.1f,  0.14f, 0.85f, 0.14f); // leg R
    add_box(m, -0.25f, 1.0f, 0.1f,  0.12f, 0.35f, 0.12f); // arm L
    add_box(m,  0.25f, 1.0f, 0.1f,  0.12f, 0.35f, 0.12f); // arm R
}

// ─── T-Rex ─────────────────────────────────────────────────────────────────
void mesh_gen_trex(Mesh *m) {
    memset(m, 0, sizeof(*m));
    add_box(m,  0.00f, 0.9f, 0.0f,  0.60f, 0.70f, 1.00f); // body
    add_box(m,  0.00f, 1.5f, 0.4f,  0.40f, 0.40f, 0.50f); // neck
    add_box(m,  0.00f, 1.8f, 0.8f,  0.38f, 0.35f, 0.65f); // head (big jaw)
    add_box(m,  0.00f, 0.7f,-0.6f,  0.22f, 0.80f, 0.22f); // tail
    add_box(m, -0.35f, 0.0f, 0.1f,  0.25f, 1.00f, 0.25f); // leg L
    add_box(m,  0.35f, 0.0f, 0.1f,  0.25f, 1.00f, 0.25f); // leg R
    add_box(m, -0.40f, 1.2f, 0.2f,  0.15f, 0.20f, 0.15f); // tiny arm L
    add_box(m,  0.40f, 1.2f, 0.2f,  0.15f, 0.20f, 0.15f); // tiny arm R
}

// ─── Triceratops ───────────────────────────────────────────────────────────
void mesh_gen_trice(Mesh *m) {
    memset(m, 0, sizeof(*m));
    add_box(m,  0.00f, 0.7f, 0.0f,  0.75f, 0.65f, 1.20f); // body
    add_box(m,  0.00f, 0.9f, 0.7f,  0.50f, 0.45f, 0.50f); // neck
    add_box(m,  0.00f, 0.9f, 1.1f,  0.45f, 0.45f, 0.45f); // head
    add_box(m,  0.00f, 1.1f, 1.25f, 0.08f, 0.50f, 0.08f); // center horn
    add_box(m, -0.20f, 1.0f, 1.15f, 0.07f, 0.35f, 0.07f); // left horn
    add_box(m,  0.20f, 1.0f, 1.15f, 0.07f, 0.35f, 0.07f); // right horn
    add_box(m,  0.00f, 0.9f, 1.2f,  0.60f, 0.50f, 0.10f); // frill
    add_box(m, -0.42f, 0.0f, 0.3f,  0.22f, 0.75f, 0.22f); // front leg L
    add_box(m,  0.42f, 0.0f, 0.3f,  0.22f, 0.75f, 0.22f); // front leg R
    add_box(m, -0.42f, 0.0f,-0.5f,  0.22f, 0.75f, 0.22f); // rear leg L
    add_box(m,  0.42f, 0.0f,-0.5f,  0.22f, 0.75f, 0.22f); // rear leg R
    add_box(m,  0.00f, 0.7f,-0.7f,  0.18f, 0.55f, 0.18f); // tail
}

// ─── Weapons ───────────────────────────────────────────────────────────────
void mesh_gen_pistol(Mesh *m) {
    memset(m, 0, sizeof(*m));
    add_box(m, 0.0f, 0.0f, 0.0f,  0.06f, 0.12f, 0.25f); // grip
    add_box(m, 0.0f, 0.1f, 0.1f,  0.05f, 0.07f, 0.28f); // slide
}

void mesh_gen_rifle(Mesh *m) {
    memset(m, 0, sizeof(*m));
    add_box(m, 0.0f, 0.0f, 0.0f,  0.05f, 0.10f, 0.80f); // barrel+stock
    add_box(m, 0.0f, 0.0f,-0.1f,  0.06f, 0.16f, 0.20f); // mag
    add_box(m, 0.0f, 0.0f, 0.3f,  0.04f, 0.04f, 0.30f); // barrel tip
}

void mesh_gen_shotgun(Mesh *m) {
    memset(m, 0, sizeof(*m));
    add_box(m, 0.0f, 0.0f, 0.0f,  0.06f, 0.10f, 0.70f); // body
    add_box(m, 0.0f,-0.02f,0.1f,  0.05f, 0.06f, 0.45f); // pump
    add_box(m, 0.0f, 0.0f, 0.35f, 0.07f, 0.07f, 0.08f); // shell port
}

// ─── Environment ───────────────────────────────────────────────────────────
void mesh_gen_mg(Mesh *m) {
    memset(m, 0, sizeof(*m));
    add_box(m, 0.0f, 0.0f, 0.0f,  0.06f, 0.10f, 0.90f); // lauf lang
    add_box(m, 0.0f, 0.0f,-0.15f, 0.07f, 0.18f, 0.25f); // griff
    add_box(m, 0.0f, 0.0f,-0.05f, 0.08f, 0.08f, 0.50f); // gehäuse
    add_box(m, 0.0f,-0.06f,0.10f, 0.05f, 0.12f, 0.35f); // magazin unten
    add_box(m, 0.0f, 0.0f, 0.42f, 0.04f, 0.04f, 0.10f); // mündung
}

void mesh_gen_tree(Mesh *m) {
    memset(m, 0, sizeof(*m));
    add_box(m, 0.0f, 0.0f, 0.0f,  0.20f, 2.2f, 0.20f); // trunk
    add_box(m, 0.0f, 2.2f, 0.0f,  1.40f, 1.5f, 1.40f); // canopy bottom
    add_box(m, 0.0f, 3.4f, 0.0f,  1.00f, 1.2f, 1.00f); // canopy mid
    add_box(m, 0.0f, 4.3f, 0.0f,  0.60f, 0.9f, 0.60f); // canopy top
}

void mesh_gen_rock(Mesh *m) {
    memset(m, 0, sizeof(*m));
    add_box(m,  0.00f, 0.0f, 0.0f, 0.90f, 0.65f, 0.80f);
    add_box(m,  0.25f, 0.4f, 0.1f, 0.50f, 0.40f, 0.55f);
    add_box(m, -0.20f, 0.3f,-0.1f, 0.45f, 0.35f, 0.45f);
}

void mesh_gen_ground(Mesh *m) {
    memset(m, 0, sizeof(*m));
    // Large flat quad (120x120)
    float s = 60.0f;
    int b = 0;
    float verts[][3] = {{-s,0,-s},{s,0,-s},{s,0,s},{-s,0,s}};
    float uvs[][2]   = {{0,0},{8,0},{8,8},{0,8}};
    float norm[]     = {0,1,0};
    for (int i=0;i<4;i++) {
        m->verts[  i*3+0] = verts[i][0];
        m->verts[  i*3+1] = verts[i][1];
        m->verts[  i*3+2] = verts[i][2];
        m->normals[i*3+0] = norm[0];
        m->normals[i*3+1] = norm[1];
        m->normals[i*3+2] = norm[2];
        m->uvs[i*2+0] = uvs[i][0];
        m->uvs[i*2+1] = uvs[i][1];
    }
    m->indices[0]=0; m->indices[1]=1; m->indices[2]=2;
    m->indices[3]=0; m->indices[4]=2; m->indices[5]=3;
    m->vert_count  = 4;
    m->index_count = 6;
    (void)b;
}
