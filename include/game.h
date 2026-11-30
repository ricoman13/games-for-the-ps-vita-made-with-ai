#pragma once
#include <vitaGL.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ─── Screen ────────────────────────────────────────────────────────────────
#define SCREEN_W   960
#define SCREEN_H   544

// ─── Math helpers ──────────────────────────────────────────────────────────
#define PI         3.14159265358979323846f
#define DEG2RAD(d) ((d)*PI/180.0f)
#define MAX(a,b)   ((a)>(b)?(a):(b))
#define MIN(a,b)   ((a)<(b)?(a):(b))
#define CLAMP(v,lo,hi) MAX(lo,MIN(hi,v))

typedef struct { float x, y, z; } Vec3;
typedef struct { float x, y; }    Vec2;

static inline Vec3 vec3_add(Vec3 a, Vec3 b){ return (Vec3){a.x+b.x, a.y+b.y, a.z+b.z}; }
static inline Vec3 vec3_sub(Vec3 a, Vec3 b){ return (Vec3){a.x-b.x, a.y-b.y, a.z-b.z}; }
static inline Vec3 vec3_scale(Vec3 a,float s){ return (Vec3){a.x*s, a.y*s, a.z*s}; }
static inline float vec3_dot(Vec3 a, Vec3 b){ return a.x*b.x+a.y*b.y+a.z*b.z; }
static inline float vec3_len(Vec3 a){ return sqrtf(vec3_dot(a,a)); }
static inline Vec3 vec3_norm(Vec3 a){ float l=vec3_len(a); if(l<0.0001f) return (Vec3){0,0,0}; return vec3_scale(a,1.0f/l); }
static inline float vec3_dist(Vec3 a, Vec3 b){ return vec3_len(vec3_sub(a,b)); }

// ─── Game limits ───────────────────────────────────────────────────────────
#define MAX_DINOS      20
#define MAX_WEAPONS    10
#define MAX_BULLETS    50
#define MAX_VERTS      2048
#define MAX_TRIS       1024
#define MAX_TREES      60
#define MAX_ROCKS      30
#define NUM_ZONES       3

// ─── Dino types ────────────────────────────────────────────────────────────
typedef enum { DINO_RAPTOR=0, DINO_TREX, DINO_TRICE, DINO_COUNT } DinoType;

static const float DINO_HEALTH[DINO_COUNT]  = {  60.0f, 300.0f, 180.0f };
static const float DINO_SPEED[DINO_COUNT]   = {  0.10f,  0.06f,  0.07f };
static const float DINO_DAMAGE[DINO_COUNT]  = {  15.0f,  40.0f,  25.0f };
static const float DINO_SIGHT[DINO_COUNT]   = {  14.0f,  20.0f,  12.0f };
static const float DINO_ATTACK_R[DINO_COUNT]= {   1.8f,   3.0f,   2.5f };
static const float DINO_SCALE[DINO_COUNT]   = {   1.0f,   3.0f,   2.2f };

// ─── Weapon types ──────────────────────────────────────────────────────────
typedef enum { WPN_PISTOL=0, WPN_RIFLE, WPN_SHOTGUN, WPN_MG, WPN_COUNT } WeaponType;

static const int   WPN_AMMO_MAX[WPN_COUNT]  = {  30,  90,  24, 200 };
static const float WPN_DAMAGE[WPN_COUNT]    = {  25.0f, 40.0f, 20.0f, 15.0f };  // shotgun per pellet
static const int   WPN_PELLETS[WPN_COUNT]   = {   1,    1,    6,    1 };
static const float WPN_FIRE_RATE[WPN_COUNT] = {   0.4f, 0.15f, 0.8f, 0.06f };  // seconds between shots
static const char* __attribute__((unused)) WPN_NAME[WPN_COUNT] = { "PISTOL","RIFLE","SHOTGUN","MG42" };

// ─── OBJ mesh ──────────────────────────────────────────────────────────────
typedef struct {
  float verts[MAX_VERTS*3];
  float normals[MAX_VERTS*3];
  float uvs[MAX_VERTS*2];
  unsigned short indices[MAX_TRIS*3];
  int   vert_count;
  int   index_count;
} Mesh;

// ─── Entity ────────────────────────────────────────────────────────────────
typedef struct {
  int      active;
  DinoType type;
  Vec3     pos;
  float    yaw;          // facing direction (radians)
  float    health;
  float    max_health;

  // AI state
  enum { AI_PATROL=0, AI_CHASE, AI_ATTACK } state;
  Vec3  patrol_target;
  float attack_timer;
  float roam_timer;
  float anim_timer;
  int   zone;
} Dino;

typedef struct {
  int        active;
  WeaponType type;
  Vec3       pos;
  int        ammo;
  float      bob_timer;
} WeaponPickup;

typedef struct {
  int   active;
  Vec3  pos;
  Vec3  vel;
  float damage;
  int   pellet_count;  // for shotgun spread
} Bullet;

// ─── Player ────────────────────────────────────────────────────────────────
typedef struct {
  Vec3  pos;
  float yaw;     // horizontal look (radians)
  float pitch;   // vertical look (radians)
  float health;
  float max_health;

  int        has_weapon[WPN_COUNT];
  int        ammo[WPN_COUNT];
  WeaponType current_weapon;
  float      fire_timer;    // cooldown remaining
  float      bob_timer;     // weapon bob
  float      hurt_flash;    // red flash timer
  int        dead;
} Player;

// ─── World prop ────────────────────────────────────────────────────────────
typedef struct { Vec3 pos; float scale; int type; } Prop;

// ─── Game state ────────────────────────────────────────────────────────────
typedef enum {
  GS_TITLE=0,
  GS_PLAYING,
  GS_PAUSED,
  GS_WIN,
  GS_DEAD
} GameState;

typedef struct {
  GameState state;
  Player    player;
  Dino      dinos[MAX_DINOS];
  WeaponPickup pickups[MAX_WEAPONS];
  Bullet    bullets[MAX_BULLETS];
  Prop      trees[MAX_TREES];
  Prop      rocks[MAX_ROCKS];

  int  dinos_alive;
  int  dinos_total;
  int  current_zone;
  float zone_clear_timer;

  // Meshes
  Mesh mesh_dino[DINO_COUNT];
  Mesh mesh_weapon[WPN_COUNT];
  Mesh mesh_tree;
  Mesh mesh_rock;
  Mesh mesh_ground;

  // Textures (GL IDs)
  GLuint tex_ground;
  GLuint tex_dino;
  GLuint tex_weapon;
  GLuint tex_hud;

  float delta;       // frame delta time in seconds
  float time;        // total elapsed time
} Game;

// ─── Function prototypes ───────────────────────────────────────────────────
// main.c
void game_init(Game *g);
void game_update(Game *g);
void game_render(Game *g);
void game_free(Game *g);

// input.c
void input_update(Game *g);

// player.c
void player_init(Player *p);
void player_update(Game *g);
void player_shoot(Game *g);

// dino.c
void dino_init(Game *g);
void dino_update_all(Game *g);
void dino_spawn(Game *g, DinoType t, Vec3 pos, int zone);

// render.c
void render_init(void);
void render_frame(Game *g);
void render_mesh(Mesh *m, Vec3 pos, float yaw, float scale, GLuint tex);
void render_ground(Game *g);
void render_hud(Game *g);
void render_title(Game *g);
void render_win(Game *g);
void render_dead(Game *g);

// mesh.c
int  mesh_load_obj(Mesh *m, const char *path);
void mesh_gen_raptor(Mesh *m);
void mesh_gen_trex(Mesh *m);
void mesh_gen_trice(Mesh *m);
void mesh_gen_pistol(Mesh *m);
void mesh_gen_rifle(Mesh *m);
void mesh_gen_shotgun(Mesh *m);
void mesh_gen_mg(Mesh *m);
void mesh_gen_tree(Mesh *m);
void mesh_gen_rock(Mesh *m);
void mesh_gen_ground(Mesh *m);

// texture.c
GLuint tex_load_raw(const char *path, int w, int h);
GLuint tex_gen_ground(void);
GLuint tex_gen_dino(void);
GLuint tex_gen_weapon(void);
GLuint tex_gen_hud(void);

// world.c
void world_gen(Game *g, int zone);
void world_populate_dinos(Game *g, int zone);

// collision.c
int   col_sphere_sphere(Vec3 a, float ra, Vec3 b, float rb);
Vec3  col_slide(Vec3 pos, Vec3 move, Prop *props, int count, float radius);
