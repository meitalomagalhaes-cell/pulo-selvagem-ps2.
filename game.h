/* Pulo Selvagem - PS2: logica do jogo (portatil, sem dependencia de PS2) */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#include "gfx.h"

#define TOTAL 30
#define MAXBOX 760
#define MAXGEM 520
#define MAXEN 90
#define MAXSP 90
#define MAXSPR 16
#define MAXCP 28
#define MAXCH 24
#define MAXTREE 1500
#define MAXTUN 24
#define MAXPART 120

enum { K_GROUND, K_WALL, K_TUN, K_RAFT, K_STONE, K_BRIDGE };
enum { E_MUSH, E_FROG, E_SPIKY, E_SNAKE, E_BEE };
enum { I_HEART, I_SHIELD, I_BOOTS, I_TREASURE, I_STAR };
enum { ST_MENU, ST_PLAY, ST_PAUSE, ST_END, ST_CREDITS };

typedef struct { float x0, x1, y0, y1, z0, z1; int kind, mv, axis; float cx, cz, hw, hd, amp, spd, ph, curx, curz; } Box;
typedef struct { float x, y, z; int got; } Gem;
typedef struct { float bx, bz, y, range, spd, t; int axis, kind, dead; float deadt; V3 pos; } Enemy;
typedef struct { float x0, x1, z0, z1, y; } Spike;
typedef struct { float x, y, z, t; } Spring;
typedef struct { float x, y, z; int on; } Checkpoint;
typedef struct { float x, y, z, open; int item, opened; } Chest;
typedef struct { float x, z, s; int type; } Tree;
typedef struct { float z, len; int seen; } Tunnel;

typedef struct {
  Box box[MAXBOX]; int nbox;
  Gem gem[MAXGEM]; int ngem;
  Enemy en[MAXEN]; int nen;
  Spike sp[MAXSP]; int nsp;
  Spring spr[MAXSPR]; int nspr;
  Checkpoint cp[MAXCP]; int ncp;
  Chest ch[MAXCH]; int nch;
  Tree tree[MAXTREE]; int ntree;
  Tunnel tun[MAXTUN]; int ntun;
  V3 start, portal;
  float endZ;
  int theme;
} Level;

typedef struct {
  V3 pos, vel;
  float yaw, coy, jbuf, h, spin, spinCd, invul, shield, boost, sq, crouchK;
  int grounded, ground, airJ, crouch, cut, hearts, cp;
} Player;

typedef struct { V3 p, v; float life; uint32_t col; } Part;

typedef struct {
  float mx, mz, camx;
  int jump, jumpHeld, spin, crouch;
  int up, down, left, right, ok, start;
} Input;

typedef struct {
  int state, charId, levelSel, li;
  Level L; Player p;
  int gems, chests, bonus, deaths, score, stars;
  float time, t, camYaw, endT, fwT;
  int bestScore[TOTAL], bestStars[TOTAL];
  char msg[48]; float msgT;
  Part part[MAXPART]; int partI;
  uint32_t rng;
} Game;

extern const float CHAR_SPEED[3];
extern const int CHAR_HEARTS[3];
extern const char *CHAR_NAME[3];
extern const char *THEME_NAME[6];

void game_init(Game *g);
void game_start(Game *g, int li);
void game_step(Game *g, const Input *in, float dt);
int  game_total_score(const Game *g);
int  game_done_count(const Game *g);
void game_msg(Game *g, const char *s, float t);
void game_burst(Game *g, V3 p, uint32_t col, int n, float speed);

typedef struct { uint32_t skyTop, skyBot, fog, grass, dirt, crown, trunk, water, accent; } Theme;
extern const Theme THEMES[6];
#endif
