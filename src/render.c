#include "game.h"

// ─── HUD ortho matrix (set once at init) ──────────────────────────────────
static float hud_proj[16];
static float hud_view[16];

static void setup_hud_matrices(void) {
    float l=0,r=SCREEN_W,b=SCREEN_H,t=0,n=-1.0f,f=1.0f;
    hud_proj[0]=2.0f/(r-l); hud_proj[1]=0;          hud_proj[2]=0;           hud_proj[3]=0;
    hud_proj[4]=0;          hud_proj[5]=2.0f/(t-b); hud_proj[6]=0;           hud_proj[7]=0;
    hud_proj[8]=0;          hud_proj[9]=0;          hud_proj[10]=-2.0f/(f-n); hud_proj[11]=0;
    hud_proj[12]=-(r+l)/(r-l); hud_proj[13]=-(t+b)/(t-b); hud_proj[14]=-(f+n)/(f-n); hud_proj[15]=1;
    for(int i=0;i<16;i++) hud_view[i]=(i%5==0)?1.0f:0.0f;
}

void render_init(void) {
    glClearColor(0.35f, 0.55f, 0.25f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    setup_hud_matrices();
}

// ─── Draw mesh ─────────────────────────────────────────────────────────────
void render_mesh(Mesh *m, Vec3 pos, float yaw, float scale, GLuint tex) {
    if (m->vert_count == 0) return;
    (void)tex;
    glPushMatrix();
    glTranslatef(pos.x, pos.y, pos.z);
    glRotatef(yaw * (180.0f/PI), 0,1,0);
    glScalef(scale, scale, scale);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, m->verts);
    if (m->index_count > 0)
        glDrawElements(GL_TRIANGLES, m->index_count, GL_UNSIGNED_SHORT, m->indices);
    else
        glDrawArrays(GL_TRIANGLES, 0, m->vert_count);
    glDisableClientState(GL_VERTEX_ARRAY);
    glPopMatrix();
}

// ─── Ground ────────────────────────────────────────────────────────────────
void render_ground(Game *g) {
    (void)g;
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.4f, 0.6f, 0.2f, 1.0f);
    float s = 60.0f;
    float verts[] = {-s,0,-s, s,0,-s, s,0,s, -s,0,s};
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, verts);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDisableClientState(GL_VERTEX_ARRAY);
    glEnable(GL_TEXTURE_2D);
}

// ─── 2D rect helper ────────────────────────────────────────────────────────
static void draw_rect_2d(float x, float y, float w, float h,
                          float r, float gg, float b, float a) {
    float verts[] = {x,y,0, x+w,y,0, x+w,y+h,0, x,y+h,0};
    glColor4f(r,gg,b,a);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, verts);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDisableClientState(GL_VERTEX_ARRAY);
}

// ─── HUD ───────────────────────────────────────────────────────────────────
void render_hud(Game *g) {
    Player *p = &g->player;

    // Save 3D matrices
    float old_proj[16], old_view[16];
    glGetFloatv(GL_PROJECTION_MATRIX, old_proj);
    glGetFloatv(GL_MODELVIEW_MATRIX,  old_view);

    // Switch to 2D
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(hud_proj);
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(hud_view);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnableClientState(GL_VERTEX_ARRAY);

    // Hurt flash
    if (p->hurt_flash > 0.0f)
        draw_rect_2d(0,0,SCREEN_W,SCREEN_H, 0.8f,0.05f,0.05f, p->hurt_flash*0.4f);

    // Health bar bg
    draw_rect_2d(20, SCREEN_H-50, 200, 22, 0.1f,0.1f,0.1f,0.7f);
    // Health bar fill
    float hfill = (p->health/p->max_health)*196.0f;
    draw_rect_2d(22, SCREEN_H-48, hfill, 18, 0.1f,0.8f,0.2f,0.9f);

    // Ammo bar
    if (p->has_weapon[p->current_weapon]) {
        draw_rect_2d(SCREEN_W-220, SCREEN_H-50, 200, 22, 0.1f,0.1f,0.1f,0.7f);
        float afill = ((float)p->ammo[p->current_weapon]/WPN_AMMO_MAX[p->current_weapon])*196.0f;
        draw_rect_2d(SCREEN_W-218, SCREEN_H-48, afill, 18, 0.9f,0.7f,0.1f,0.9f);
    }

    // Crosshair
    float cx=SCREEN_W*0.5f, cy=SCREEN_H*0.5f;
    glColor4f(1,1,1,0.9f);
    draw_rect_2d(cx-12, cy-1.5f, 8, 3, 1,1,1,0.9f);
    draw_rect_2d(cx+4,  cy-1.5f, 8, 3, 1,1,1,0.9f);
    draw_rect_2d(cx-1.5f, cy-12, 3, 8, 1,1,1,0.9f);
    draw_rect_2d(cx-1.5f, cy+4,  3, 8, 1,1,1,0.9f);

    // Dino counter (top right)
    int col=0;
    for (int i=0;i<MAX_DINOS;i++) {
        if (!g->dinos[i].active) continue;
        float bx = SCREEN_W-30.0f-col*16.0f;
        DinoType t = g->dinos[i].type;
        float dr=0.9f,dg=0.2f,db=0.2f;
        if (t==DINO_TREX)  { dr=0.9f; dg=0.5f; db=0.1f; }
        if (t==DINO_TRICE) { dr=0.6f; dg=0.2f; db=0.8f; }
        draw_rect_2d(bx,16,12,12,dr,dg,db,0.85f);
        col++;
    }

    // Zone indicator (top center)
    for (int z=0;z<NUM_ZONES;z++) {
        float bx = SCREEN_W*0.5f-(NUM_ZONES*18)*0.5f+z*18;
        float zg = (z<=g->current_zone)?0.9f:0.3f;
        draw_rect_2d(bx,14,14,14, 0.2f,zg,0.2f,0.9f);
    }

    // Weapon model (bottom right corner) - 3D in 2D viewport
    if (p->has_weapon[p->current_weapon]) {
        glDisableClientState(GL_VERTEX_ARRAY);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);

        glClear(GL_DEPTH_BUFFER_BIT);

        float wp_proj[16];
        float wfov = 1.0f/tanf(0.6f);
        float wn=0.01f, wf=10.0f;
        wp_proj[0]=wfov; wp_proj[1]=0;    wp_proj[2]=0;                wp_proj[3]=0;
        wp_proj[4]=0;    wp_proj[5]=wfov; wp_proj[6]=0;                wp_proj[7]=0;
        wp_proj[8]=0;    wp_proj[9]=0;    wp_proj[10]=(wf+wn)/(wn-wf); wp_proj[11]=-1;
        wp_proj[12]=0;   wp_proj[13]=0;   wp_proj[14]=(2*wf*wn)/(wn-wf); wp_proj[15]=0;

        glMatrixMode(GL_PROJECTION);
        glLoadMatrixf(wp_proj);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslatef(0.35f, -0.35f, -0.8f);
        glRotatef(sinf(g->time*6.0f)*2.0f, 0,0,1);
        glRotatef(-10, 1,0,0);

        WeaponType wt = p->current_weapon;
        if (wt==WPN_PISTOL)  glColor4f(0.5f,0.5f,0.55f,1);
        else if(wt==WPN_RIFLE) glColor4f(0.4f,0.4f,0.4f,1);
        else                   glColor4f(0.35f,0.35f,0.4f,1);

        render_mesh(&g->mesh_weapon[wt], (Vec3){0,0,0}, 0, 1.0f, g->tex_weapon);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_DEPTH_TEST);
        glEnableClientState(GL_VERTEX_ARRAY);
    }

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);

    // Restore 3D matrices
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(old_proj);
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(old_view);
}

// ─── Screens ───────────────────────────────────────────────────────────────
static void begin_2d(void) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION); glLoadMatrixf(hud_proj);
    glMatrixMode(GL_MODELVIEW);  glLoadMatrixf(hud_view);
    glEnableClientState(GL_VERTEX_ARRAY);
}

static void end_2d(void) {
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
}

void render_title(Game *g) {
    glClearColor(0.05f,0.15f,0.05f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    begin_2d();
    draw_rect_2d(80,  160, SCREEN_W-160, 80, 0.1f,0.4f,0.1f,0.95f);
    draw_rect_2d(160, 280, SCREEN_W-320, 50, 0.0f,0.2f,0.0f,0.8f);
    if ((int)(g->time*2)%2==0)
        draw_rect_2d(SCREEN_W*0.5f-100, 380, 200, 40, 0.2f,0.7f,0.2f,0.85f);
    end_2d();
}

void render_win(Game *g) {
    glClearColor(0,0.1f,0,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    begin_2d();
    draw_rect_2d(100,180,SCREEN_W-200,80, 0.1f,0.6f,0.1f,0.95f);
    if ((int)(g->time*2)%2==0)
        draw_rect_2d(SCREEN_W*0.5f-100,400,200,40, 0.3f,0.9f,0.3f,0.9f);
    end_2d();
}

void render_dead(Game *g) {
    glClearColor(0.2f,0,0,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    begin_2d();
    draw_rect_2d(100,180,SCREEN_W-200,80, 0.6f,0.05f,0.05f,0.95f);
    if ((int)(g->time*2)%2==0)
        draw_rect_2d(SCREEN_W*0.5f-100,400,200,40, 0.8f,0.2f,0.2f,0.9f);
    end_2d();
}

// ─── Main render frame ─────────────────────────────────────────────────────
void render_frame(Game *g) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (g->state == GS_TITLE) { render_title(g); return; }
    if (g->state == GS_WIN)   { render_win(g);   return; }
    if (g->state == GS_DEAD)  { render_dead(g);  return; }

    Player *p = &g->player;

    // Perspective matrix
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)SCREEN_W/(float)SCREEN_H;
    float f = 1.0f/tanf(1.3089969f*0.5f);
    float nz=0.1f, fz=120.0f;
    float proj[16] = {
        f/aspect,0,0,0, 0,f,0,0,
        0,0,(fz+nz)/(nz-fz),-1,
        0,0,(2*fz*nz)/(nz-fz),0
    };
    glLoadMatrixf(proj);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // View matrix
    float ex=p->pos.x, ey=p->pos.y+1.65f, ez=p->pos.z;
    float lx=ex-sinf(p->yaw)*cosf(p->pitch);
    float ly=ey-sinf(p->pitch);
    float lz=ez-cosf(p->yaw)*cosf(p->pitch);
    Vec3 fv=vec3_norm((Vec3){lx-ex,ly-ey,lz-ez});
    Vec3 up={0,1,0};
    Vec3 sv=vec3_norm((Vec3){fv.y*up.z-fv.z*up.y,fv.z*up.x-fv.x*up.z,fv.x*up.y-fv.y*up.x});
    Vec3 uv={sv.y*fv.z-sv.z*fv.y,sv.z*fv.x-sv.x*fv.z,sv.x*fv.y-sv.y*fv.x};
    float view[16]={
        sv.x,uv.x,-fv.x,0, sv.y,uv.y,-fv.y,0, sv.z,uv.z,-fv.z,0,
        -(sv.x*ex+sv.y*ey+sv.z*ez),
        -(uv.x*ex+uv.y*ey+uv.z*ez),
         (fv.x*ex+fv.y*ey+fv.z*ez),1
    };
    glLoadMatrixf(view);

    // World
    render_ground(g);

    glColor4f(0.3f,0.6f,0.15f,1);
    for(int i=0;i<MAX_TREES;i++){
        if(g->trees[i].scale==0) continue;
        render_mesh(&g->mesh_tree,g->trees[i].pos,(float)i*0.8f,g->trees[i].scale,g->tex_ground);
    }
    glColor4f(0.7f,0.65f,0.6f,1);
    for(int i=0;i<MAX_ROCKS;i++){
        if(g->rocks[i].scale==0) continue;
        render_mesh(&g->mesh_rock,g->rocks[i].pos,(float)i*1.3f,g->rocks[i].scale,g->tex_ground);
    }
    for(int i=0;i<MAX_WEAPONS;i++){
        WeaponPickup *wp=&g->pickups[i];
        if(!wp->active) continue;
        Vec3 pos=wp->pos;
        pos.y=0.4f+sinf(g->time*2.5f+i)*0.15f;
        glColor4f(1,1,0.3f,1);
        render_mesh(&g->mesh_weapon[wp->type],pos,g->time*1.5f,0.8f,g->tex_weapon);
    }
    for(int i=0;i<MAX_DINOS;i++){
        Dino *d=&g->dinos[i];
        if(!d->active) continue;
        if(d->type==DINO_RAPTOR)     glColor4f(0.20f,0.55f,0.15f,1);
        else if(d->type==DINO_TREX)  glColor4f(0.15f,0.40f,0.10f,1);
        else                         glColor4f(0.55f,0.38f,0.18f,1);
        if(d->health<d->max_health*0.3f) glColor4f(0.9f,0.3f,0.2f,1);
        Vec3 pos=d->pos;
        pos.y=fabsf(sinf(d->anim_timer))*0.08f*DINO_SCALE[d->type];
        render_mesh(&g->mesh_dino[d->type],pos,d->yaw,DINO_SCALE[d->type],g->tex_dino);
    }

    render_hud(g);

    if(g->state==GS_PAUSED){
        begin_2d();
        draw_rect_2d(0,0,SCREEN_W,SCREEN_H,0,0,0,0.5f);
        draw_rect_2d(SCREEN_W*0.5f-100,SCREEN_H*0.5f-30,200,60,0.2f,0.2f,0.2f,0.9f);
        end_2d();
    }
}
