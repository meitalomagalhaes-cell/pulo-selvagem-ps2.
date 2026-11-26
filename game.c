#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

const float CHAR_SPEED[3] = { 1.18f, 1.0f, 1.05f };
const int CHAR_HEARTS[3] = { 3, 4, 3 };
const char *CHAR_NAME[3] = { "CHISPA", "DOG", "GAT" };
const char *THEME_NAME[6] = { "FLORESTA ENSOLARADA", "VALE DAS CACHOEIRAS", "SELVA AO ENTARDECER", "BOSQUE DE OUTONO", "FLORESTA NEVADA", "PANTANO MISTERIOSO" };
const Theme THEMES[6] = {
  { RGB(42,157,244), RGB(223,246,255), RGB(212,241,255), RGB(76,150,60),  RGB(120,84,48),  RGB(52,150,60),  RGB(110,78,44),  RGB(37,185,255), RGB(255,122,24) },
  { RGB(58,130,240), RGB(255,232,184), RGB(242,236,208), RGB(96,170,70),  RGB(118,104,86), RGB(36,120,70),  RGB(96,70,40),   RGB(32,216,208), RGB(46,230,214) },
  { RGB(74,42,154),  RGB(255,161,77),  RGB(255,184,120), RGB(52,150,90),  RGB(104,66,44),  RGB(36,150,100), RGB(130,92,52),  RGB(31,181,196), RGB(255,79,184) },
  { RGB(90,141,224), RGB(255,217,160), RGB(255,230,196), RGB(140,150,60), RGB(120,76,44),  RGB(220,110,30), RGB(100,70,40),  RGB(58,160,200), RGB(255,90,46) },
  { RGB(111,168,255),RGB(234,244,255), RGB(232,242,255), RGB(226,236,246),RGB(138,147,168),RGB(40,120,90),  RGB(100,70,44),  RGB(111,208,232),RGB(77,155,255) },
  { RGB(42,58,106),  RGB(168,216,176), RGB(168,200,176), RGB(70,130,70),  RGB(74,58,42),   RGB(42,110,74),  RGB(70,52,34),   RGB(58,138,90),  RGB(184,90,255) }
};

static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

/* ================= gerador de fases ================= */
static Level *Lv;
static float Z, Y, D;
static uint32_t rs;
static float rnd(void) { rs = rs * 1664525u + 1013904223u; return (float)(rs >> 8) / 16777216.0f; }
static float rr(float a, float b) { return a + (b - a) * rnd(); }
static int ri(int n) { return (int)(rnd() * n) % n; }

static Box *addbox(float x0, float x1, float y0, float y1, float z0, float z1, int kind) {
  Box *b;
  if (Lv->nbox >= MAXBOX) return &Lv->box[MAXBOX - 1];
  b = &Lv->box[Lv->nbox++];
  memset(b, 0, sizeof(*b));
  b->x0 = x0; b->x1 = x1; b->y0 = y0; b->y1 = y1; b->z0 = z0; b->z1 = z1; b->kind = kind;
  return b;
}
static void gem(float x, float y, float z) { if (Lv->ngem < MAXGEM) { Gem *g = &Lv->gem[Lv->ngem++]; g->x = x; g->y = y; g->z = z; g->got = 0; } }
static void gemrow(float x, float y, float z, int n, float dx, float dz) { int i; for (i = 0; i < n; i++) gem(x + dx * i, y, z + dz * i); }
static void gemarc(float x, float y, float za, float zb, int n, float h) {
  int i; for (i = 0; i < n; i++) { float t = (i + .5f) / n; gem(x, y + sinf(3.14159f * t) * h, za + (zb - za) * t); }
}
static void spikes(float x, float top, float z, float w, float d) {
  if (Lv->nsp < MAXSP) { Spike *s = &Lv->sp[Lv->nsp++]; s->x0 = x - w / 2; s->x1 = x + w / 2; s->z0 = z - d / 2; s->z1 = z + d / 2; s->y = top; }
}
static void enemy(float x, float top, float z, float range, int axis, float spd, int kind) {
  if (Lv->nen < MAXEN) { Enemy *e = &Lv->en[Lv->nen++]; memset(e, 0, sizeof(*e)); e->bx = x; e->bz = z; e->y = top; e->range = range; e->axis = axis; e->spd = spd; e->kind = kind; e->t = rnd() * 6; e->pos = v3(x, top, z); }
}
static void spring(float x, float top, float z) { if (Lv->nspr < MAXSPR) { Spring *s = &Lv->spr[Lv->nspr++]; s->x = x; s->y = top; s->z = z; s->t = 0; } }
static void checkpoint(float x, float top, float z) { if (Lv->ncp < MAXCP) { Checkpoint *c = &Lv->cp[Lv->ncp++]; c->x = x; c->y = top; c->z = z; c->on = 0; } }
static void chest(float x, float top, float z) {
  if (Lv->nch < MAXCH) { Chest *c = &Lv->ch[Lv->nch++]; c->x = x; c->y = top; c->z = z; c->open = 0; c->opened = 0; c->item = ri(5); }
}
static void seg(float len, float w, float dy, float xc) {
  int kind;
  Y += dy;
  kind = w >= 8 ? K_GROUND : ((w <= 5 && len >= 9) ? K_BRIDGE : K_STONE);
  addbox(xc - w / 2, xc + w / 2, Y - 7, Y, Z - len, Z, kind);
  if (w >= 8) {
    addbox(xc - w / 2 - 3.2f, xc - w / 2 - .6f, Y - 8, Y + 40, Z - len, Z, K_WALL);
    addbox(xc + w / 2 + .6f, xc + w / 2 + 3.2f, Y - 8, Y + 40, Z - len, Z, K_WALL);
  }
  Z -= len;
}
static void gap(float n) { Z -= n; }
static void plat(float x, float zc, float w, float d) { addbox(x - w / 2, x + w / 2, Y - 7, Y, zc - d / 2, zc + d / 2, K_STONE); }
static void mover(float x, float zc, float w, float d, int axis, float amp, float spd, float ph) {
  Box *b = addbox(x - w / 2, x + w / 2, Y - .6f, Y, zc - d / 2, zc + d / 2, K_RAFT);
  b->mv = 1; b->axis = axis; b->cx = x; b->cz = zc; b->hw = w / 2; b->hd = d / 2; b->amp = amp; b->spd = spd; b->ph = ph; b->curx = x; b->curz = zc;
}
static void tunnel(float zc, float len, float w) {
  addbox(-w / 2 - .5f, w / 2 + .5f, Y + 1.05f, Y + 2.15f, zc - len / 2, zc + len / 2, K_TUN);
  if (Lv->ntun < MAXTUN) { Tunnel *t = &Lv->tun[Lv->ntun++]; t->z = zc; t->len = len; t->seen = 0; }
}
static void landing(float len, float w, int nocp) {
  float z0 = Z;
  seg(len, w, 0, 0);
  if (!nocp && (D < .5f || rnd() < .6f)) checkpoint(-3.5f, Y, z0 - 2.5f);
  gemrow(0, Y + 1, z0 - 2.5f, (int)((len - 2) / 2) > 2 ? (int)((len - 2) / 2) : 2, 0, -1.9f);
  if (w >= 8 && rnd() < .4f) chest(rnd() < .5f ? -3.6f : 3.6f, Y, z0 - len / 2 - 1);
  if (D > .35f && len >= 8 && w >= 8 && rnd() < .5f) spikes(rr(-1.5f, 1.5f), Y, z0 - len + 2.5f, 2.6f, 1.6f);
}
static int kind_pick(void) { int k[5] = { E_MUSH, E_FROG, E_SPIKY, E_SNAKE, E_BEE }; return k[ri(D > .25f ? 5 : 4)]; }

static void ar_rafts(void) {
  int i, n = 3 + (int)(D * 2 + .5f); float gz = 1 + D * .8f;
  gap(1.2f);
  for (i = 0; i < n; i++) {
    int ax = (i % 2 == 0 || D < .3f) ? 0 : 1;
    mover(0, Z - 2.1f, 4.4f, 4.4f, ax, ax ? 1.3f : 2.6f + D * 1.2f, 1.2f + D * .9f, i * 2.1f + rnd());
    gem(0, Y + 1.5f, Z - 2.1f); Z -= 4.4f + gz;
  }
  Z += gz; gap(1.4f); landing(8, 10, 0);
}
static void ar_stones(void) {
  static const float xs[3] = { -2.2f, 0, 2.2f };
  int i, n = 4 + (int)(D * 3 + .5f); float gz = 2 + D * .9f;
  gap(1.4f);
  for (i = 0; i < n; i++) {
    float nx = xs[ri(3)];
    plat(nx, Z - 2.4f, 4.2f, 4.6f); gem(nx, Y + 1.4f, Z - 2.4f);
    if (i % 2 == 1 && D > .1f) enemy(nx, Y, Z - 2.4f, 1, 0, 1.6f + D, (i % 4 == 1) ? E_MUSH : E_SPIKY);
    Z -= 4.6f + gz;
  }
  Z += gz; gap(1.2f); landing(8, 10, 0);
}
static void ar_gauntlet(void) {
  float z0 = Z, len = 20 + (int)(D * 6), zc; int c = 0, max = 3 + (int)(D * 3 + .5f);
  seg(len, 11, 0, 0); checkpoint(-4, Y, z0 - 2.5f); zc = z0 - 6;
  while (zc > z0 - len + 3 && c < max) {
    enemy(rr(-1.5f, 1.5f), Y, zc, rr(2.4f, 3.4f), 0, 1.3f + D * 1.2f + rr(0, .4f), kind_pick());
    zc -= rr(4.2f, 5.4f); c++;
  }
  gemrow(0, Y + 1, z0 - 3, (int)(len / 2.4f), 0, -2.2f);
}
static void ar_spikes(void) {
  float z0 = Z, len = 18 + (int)(D * 6), zc; int i = 0;
  seg(len, 10, 0, 0); checkpoint(-3.5f, Y, z0 - 2.5f); zc = z0 - 6;
  while (zc > z0 - len + 3) {
    if (i % 2 == 0) { spikes(0, Y, zc, 9.2f, 2.0f); gemarc(0, Y + 1.3f, zc + 2.2f, zc - 2.2f, 4, 1.8f); }
    else { spikes(-3.4f, Y, zc, 3.0f, 2.6f); spikes(3.4f, Y, zc, 3.0f, 2.6f); }
    zc -= rr(4.6f, 6); i++;
  }
}
static void ar_tunnels(void) {
  int i, nT = 2 + (int)(D * 2 + .5f); float len = 8, gz = 6, tot = nT * (len + gz) + 6, z0 = Z, zc = 0;
  seg(tot, 9, 0, 0); checkpoint(-3.5f, Y, z0 - 2.5f);
  for (i = 0; i < nT; i++) {
    zc = z0 - 5 - len / 2 - i * (len + gz); tunnel(zc, len, 9);
    gemrow(0, Y + .55f, zc + len / 2 - 1, (int)(len / 2), 0, -2);
    if (D > .3f && i % 2 == 1) enemy(0, Y, zc, 3.4f, 0, 1.5f + D, E_SNAKE);
  }
  chest(3.2f, Y, zc);
}
static void ar_terrace(void) {
  int i; float h = .95f + D * .35f;
  for (i = 0; i < 3; i++) {
    float z0; gap(1.8f + D * .8f); z0 = Z; seg(7, 9, h, 0); checkpoint(-3.5f, Y, z0 - 2.5f);
    if (i % 2 == 0) enemy(0, Y, z0 - 4.5f, 2.8f, 0, 1.5f + D, kind_pick() == E_BEE ? E_MUSH : kind_pick());
    gem(0, Y + 1.4f, z0 - 3);
  }
  for (i = 0; i < 3; i++) {
    float z0; gap(1.6f); z0 = Z; seg(7, 9, -h, 0);
    if (i % 2 == 1) spikes(rr(-2, 2), Y, z0 - 4, 2.6f, 2);
    gem(0, Y + 1.4f, z0 - 3);
  }
  landing(6, 10, 1);
}
static void ar_springs(void) {
  int i, n = 2 + (int)(D * 2); float z0;
  seg(6, 3.6f, 0, 0);
  for (i = 0; i < n; i++) { spring(0, Y, Z + 1.2f); gap(6.6f); z0 = Z; gemarc(0, Y + 1.5f, z0 + 6.6f, z0, 5, 3.2f); seg(5, 3.6f, 0, 0); }
  landing(8, 10, 0);
}
static void ar_swarm(void) {
  int i; float z0 = Z, len = 22;
  seg(len, 6, 0, 0); checkpoint(-2.4f, Y, z0 - 2.5f);
  for (i = 0; i < 3 + (int)(D * 3); i++) enemy(0, Y, z0 - 5 - i * 3.3f, 2, 0, 1.8f + D * 1.1f + (i % 2) * .4f, E_BEE);
  if (D > .3f) spikes(0, Y, z0 - 12, 2, 1.6f);
  gemrow(0, Y + 1, z0 - 3, (int)(len / 2.4f), 0, -2.2f);
  landing(6, 10, 1);
}
static void (*const AR[])(void) = { ar_rafts, ar_stones, ar_gauntlet, ar_spikes, ar_tunnels, ar_terrace, ar_springs, ar_swarm };
#define NAR 8

static void gen_level(Level *L, int li) {
  int k, N, lastA = -1, lastB = -1, start;
  Lv = L; memset(L, 0, sizeof(*L)); rs = (uint32_t)(li * 977 + 13); Z = 0; Y = 0;
  L->theme = li % 6;
  D = clampf((li - 1) / 18.0f, 0, 1.3f);
  seg(14, 10, 0, 0); gemrow(0, 1, -3, 4, 0, -2);
  L->start = v3(0, 0, -2);
  if (li == 0) { chest(-3.6f, 0, -9); } else if (li == 1) { tunnel(-6, 6, 10); chest(3.6f, 0, -6.5f); }
  N = 5 + (int)(D * 6) + (li < 3 ? -2 : 0);
  start = (li * 5) % NAR;
  for (k = 0; k < N; k++) {
    int ix = (start + k * 3 + ri(3)) % NAR, guard = 0;
    if (li % 3 == 0 && li > 0 && (k == 1 || k == 3)) ix = 4;
    else while ((ix == lastA || ix == lastB) && guard++ < 12) ix = (ix + 1) % NAR;
    lastB = lastA; lastA = ix;
    AR[ix]();
  }
  { /* final: checkpoint, bandeirinhas e portal */
    float z0 = Z; seg(26, 13, 0, 0); checkpoint(-5.5f, Y, z0 - 3); gemrow(0, Y + 1, z0 - 6, 6, 0, -2);
    L->portal = v3(0, Y, z0 - 21);
  }
  L->endZ = Z;
  { /* arvores decorativas */
    float z;
    for (z = 40; z > L->endZ - 70 && L->ntree < MAXTREE - 4; z -= rr(2.2f, 3.2f)) {
      int sd;
      for (sd = -1; sd <= 1; sd += 2) {
        Tree *t = &L->tree[L->ntree++]; t->x = sd * rr(10, 16); t->z = z + rr(-.8f, .8f); t->s = rr(1.0f, 1.5f); t->type = ri(2);
        if (rnd() < .45f && L->ntree < MAXTREE) { t = &L->tree[L->ntree++]; t->x = sd * rr(17, 44); t->z = z; t->s = rr(1.4f, 2.2f); t->type = ri(2); }
      }
    }
  }
}

/* ================= jogo ================= */
void game_msg(Game *g, const char *s, float t) { strncpy(g->msg, s, 47); g->msg[47] = 0; g->msgT = t; }
void game_burst(Game *g, V3 p, uint32_t col, int n, float sp) {
  int i;
  for (i = 0; i < n; i++) {
    Part *q = &g->part[g->partI++ % MAXPART];
    g->rng = g->rng * 1664525u + 1013904223u; { float a = (float)(g->rng >> 8) / 16777216.0f * 6.28318f;
    g->rng = g->rng * 1664525u + 1013904223u; { float u = (float)(g->rng >> 8) / 16777216.0f;
    q->p = p; q->v = v3(cosf(a) * sp * u, 3 + sp * u * .8f, sinf(a) * sp * u); } }
    q->life = 1.0f; q->col = col;
  }
}
int game_total_score(const Game *g) { int i, t = 0; for (i = 0; i < TOTAL; i++) t += g->bestScore[i]; return t; }
int game_done_count(const Game *g) { int i, n = 0; for (i = 0; i < TOTAL; i++) if (g->bestStars[i] > 0) n++; return n; }

void game_init(Game *g) {
  memset(g, 0, sizeof(*g)); g->state = ST_MENU; g->rng = 12345;
}
static void respawn(Game *g, int first) {
  Player *p = &g->p; V3 pt = first ? g->L.start : v3(g->L.cp[p->cp].x + (g->L.cp[p->cp].x < 0 ? 2 : -2), g->L.cp[p->cp].y, g->L.cp[p->cp].z);
  if (!first && p->cp < 0) pt = g->L.start;
  p->pos = v3(pt.x, pt.y + .02f, pt.z); p->vel = v3(0, 0, 0); p->grounded = 0; p->ground = -1; p->invul = first ? 0 : 2; p->spin = 0; p->crouch = 0; p->h = 1.55f;
}
void game_start(Game *g, int li) {
  Player *p = &g->p;
  g->li = li; gen_level(&g->L, li);
  memset(p, 0, sizeof(*p)); p->yaw = 3.14159f; p->hearts = CHAR_HEARTS[g->charId]; p->airJ = g->charId == 2 ? 1 : 0; p->cp = -1; p->sq = 1; p->crouchK = 1; p->h = 1.55f;
  g->gems = 0; g->chests = 0; g->bonus = 0; g->deaths = 0; g->time = 0; g->t = 0; g->camYaw = 0; g->msgT = 0; g->state = ST_PLAY;
  memset(g->part, 0, sizeof(g->part));
  respawn(g, 1);
}

static int overlapxz(const Player *p, const Box *b, float r) { return p->pos.x + r > b->x0 && p->pos.x - r < b->x1 && p->pos.z + r > b->z0 && p->pos.z - r < b->z1; }
static int can_stand(const Game *g) {
  const Player *p = &g->p; int i;
  for (i = 0; i < g->L.nbox; i++) {
    const Box *b = &g->L.box[i];
    if (overlapxz(p, b, .42f) && b->y0 < p->pos.y + 1.55f && b->y1 > p->pos.y + .85f && b->y0 >= p->pos.y + .1f) return 0;
  }
  return 1;
}
static void damage(Game *g, float fromx) {
  Player *p = &g->p;
  if (p->invul > 0 || p->shield > 0 || g->state != ST_PLAY) return;
  p->hearts--; p->invul = 1.6f; p->vel.y = 8; if (p->vel.z > -6) p->vel.z = -6; p->vel.x += (p->pos.x - fromx) * 3;
  game_burst(g, v3(p->pos.x, p->pos.y + 1, p->pos.z), RGB(255, 77, 109), 10, 5);
  if (p->hearts <= 0) { g->deaths++; p->hearts = CHAR_HEARTS[g->charId]; respawn(g, p->cp < 0); game_msg(g, "VOLTANDO AO CHECKPOINT", 1.3f); }
}
static void die_fall(Game *g) {
  Player *p = &g->p; g->deaths++; p->hearts = CHAR_HEARTS[g->charId];
  game_burst(g, v3(p->pos.x, -1, p->pos.z), RGB(191, 234, 255), 18, 6);
  respawn(g, p->cp < 0); game_msg(g, "CAIU NA AGUA!", 1.3f);
}

static void move_player(Game *g, float dt) {
  Player *p = &g->p; Level *L = &g->L; int i; float r = .42f, H = p->h, py;
  p->pos.x += p->vel.x * dt;
  for (i = 0; i < L->nbox; i++) { Box *b = &L->box[i];
    if (overlapxz(p, b, r) && p->pos.y + H > b->y0 && p->pos.y < b->y1 - .05f) {
      if (p->grounded && b->y1 - p->pos.y <= .32f) p->pos.y = b->y1;
      else { if (p->vel.x > 0 || (p->vel.x == 0 && p->pos.x < (b->x0 + b->x1) / 2)) p->pos.x = b->x0 - r; else p->pos.x = b->x1 + r; p->vel.x = 0; }
    } }
  p->pos.z += p->vel.z * dt;
  for (i = 0; i < L->nbox; i++) { Box *b = &L->box[i];
    if (overlapxz(p, b, r) && p->pos.y + H > b->y0 && p->pos.y < b->y1 - .05f) {
      if (p->grounded && b->y1 - p->pos.y <= .32f) p->pos.y = b->y1;
      else { if (p->vel.z > 0 || (p->vel.z == 0 && p->pos.z < (b->z0 + b->z1) / 2)) p->pos.z = b->z0 - r; else p->pos.z = b->z1 + r; p->vel.z = 0; }
    } }
  py = p->pos.y; p->pos.y += p->vel.y * dt; p->grounded = 0; p->ground = -1;
  for (i = 0; i < L->nbox; i++) { Box *b = &L->box[i];
    if (p->pos.x + r * .8f > b->x0 && p->pos.x - r * .8f < b->x1 && p->pos.z + r * .8f > b->z0 && p->pos.z - r * .8f < b->z1) {
      if (p->vel.y <= 0 && py >= b->y1 - .06f && p->pos.y <= b->y1) {
        if (p->vel.y < -6) p->sq = .72f;
        p->pos.y = b->y1; p->vel.y = 0; p->grounded = 1; p->ground = i;
      } else if (p->vel.y > 0 && py + H <= b->y0 + .08f && p->pos.y + H >= b->y0) { p->pos.y = b->y0 - H; p->vel.y = 0; }
    } }
}
static float approach(float v, float t, float d) { return v < t ? (v + d > t ? t : v + d) : (v - d < t ? t : v - d); }

static void open_chest(Game *g, Chest *c) {
  Player *p = &g->p; c->opened = 1; g->chests++;
  game_burst(g, v3(c->x, c->y + 1, c->z), RGB(255, 210, 63), 20, 6);
  switch (c->item) {
    case I_HEART: p->hearts = CHAR_HEARTS[g->charId]; game_msg(g, "BAU: VIDA CHEIA!", 2); break;
    case I_SHIELD: p->shield = 10; game_msg(g, "BAU: ESCUDO 10S!", 2); break;
    case I_BOOTS: p->boost = 12; game_msg(g, "BAU: BOTAS VELOZES!", 2); break;
    case I_TREASURE: g->bonus += 1500; game_msg(g, "BAU: TESOURO +1500", 2); break;
    default: g->bonus += 500; game_msg(g, "BAU: ESTRELA +500", 2); break;
  }
}
static int level_score(const Game *g, int stars) {
  int s = g->gems * 100 + stars * 500 + 1000 + (int)fmaxf(0, (120 - g->time) * 5) - (g->deaths * 100 > 800 ? 800 : g->deaths * 100) + g->bonus + g->chests * 300;
  return s < 0 ? 0 : s;
}
static void win(Game *g) {
  float ratio = g->L.ngem ? (float)g->gems / (float)g->L.ngem : 1;
  g->stars = ratio >= .9f ? 3 : (ratio >= .5f ? 2 : 1);
  g->score = level_score(g, g->stars);
  if (g->score > g->bestScore[g->li]) g->bestScore[g->li] = g->score;
  if (g->stars > g->bestStars[g->li]) g->bestStars[g->li] = g->stars;
  g->state = ST_END; g->endT = 0; g->fwT = 0;
}

static void play_step(Game *g, const Input *in, float dt) {
  Player *p = &g->p; Level *L = &g->L; int i, wantC; float sp, cw, ix, iz, wx, wz, m;
  g->t += dt; g->time += dt; if (g->msgT > 0) g->msgT -= dt;
  g->camYaw += in->camx * 2.4f * dt;
  /* plataformas moveis */
  for (i = 0; i < L->nbox; i++) { Box *b = &L->box[i];
    if (b->mv) {
      float v = sinf(g->t * b->spd + b->ph) * b->amp, nx = b->cx + (b->axis == 0 ? v : 0), nz = b->cz + (b->axis == 1 ? v : 0);
      float dx = nx - b->curx, dz = nz - b->curz;
      b->curx = nx; b->curz = nz; b->x0 = nx - b->hw; b->x1 = nx + b->hw; b->z0 = nz - b->hd; b->z1 = nz + b->hd;
      if (p->ground == i) { p->pos.x += dx; p->pos.z += dz; }
    } }
  /* entrada -> mundo */
  ix = in->mx; iz = in->mz; m = sqrtf(ix * ix + iz * iz); if (m > 1) { ix /= m; iz /= m; } if (m < .18f) { ix = 0; iz = 0; }
  cw = g->camYaw; wx = ix * cosf(cw) + iz * sinf(cw); wz = -ix * sinf(cw) + iz * cosf(cw);
  wantC = in->crouch;
  if (wantC) { if (p->grounded) p->crouch = 1; } else if (p->crouch && can_stand(g)) p->crouch = 0;
  p->h = p->crouch ? .85f : 1.55f;
  if (p->shield > 0) p->shield -= dt; if (p->boost > 0) p->boost -= dt;
  sp = 7 * CHAR_SPEED[g->charId] * (p->spin > 0 ? 1.12f : 1) * (p->boost > 0 ? 1.35f : 1) * (p->crouch ? .5f : 1);
  { float acc = (p->grounded ? 75 : 40) * dt; p->vel.x = approach(p->vel.x, wx * sp, acc); p->vel.z = approach(p->vel.z, wz * sp, acc); }
  if (wx != 0 || wz != 0) { float ty = atan2f(wx, wz), d = atan2f(sinf(ty - p->yaw), cosf(ty - p->yaw)); p->yaw += d * (1 - expf(-16 * dt)); }
  if (p->grounded) { p->coy = .12f; p->airJ = g->charId == 2 ? 1 : 0; } else p->coy -= dt;
  p->jbuf -= dt; if (in->jump) p->jbuf = .14f;
  if (p->jbuf > 0 && !p->crouch) {
    if (p->coy > 0) { p->vel.y = 11; p->cut = 1; p->coy = 0; p->jbuf = 0; p->sq = 1.18f; }
    else if (p->airJ > 0 && !p->grounded) { p->vel.y = 10.4f; p->cut = 1; p->airJ--; p->jbuf = 0; p->sq = 1.2f; game_burst(g, p->pos, RGB(154, 216, 255), 8, 4); }
  }
  if (!in->jumpHeld && p->cut && p->vel.y > 3.5f) { p->vel.y *= .5f; p->cut = 0; }
  p->vel.y -= 30 * dt; if (p->vel.y < -28) p->vel.y = -28;
  if (in->spin && p->spin <= 0 && p->spinCd <= 0 && !p->crouch) { p->spin = .5f; p->spinCd = .75f; }
  if (p->spin > 0) { p->spin -= dt; if (!p->grounded && p->vel.y < -4) p->vel.y = -4; }
  p->spinCd -= dt; p->invul -= dt;
  move_player(g, dt);
  p->sq += (1 - p->sq) * (1 - expf(-12 * dt));
  p->crouchK += ((p->crouch ? .6f : 1) - p->crouchK) * (1 - expf(-14 * dt));
  if (p->pos.x < -8) p->pos.x = -8; if (p->pos.x > 8) p->pos.x = 8;
  if (p->pos.y < -1.6f) { die_fall(g); return; }
  /* gemas */
  for (i = 0; i < L->ngem; i++) { Gem *q = &L->gem[i]; float dx, dz, dy;
    if (q->got) continue; dx = p->pos.x - q->x; dz = p->pos.z - q->z; dy = p->pos.y + .8f - q->y;
    if (dx * dx + dz * dz + dy * dy < 1.1f) { q->got = 1; g->gems++; game_burst(g, v3(q->x, q->y, q->z), RGB(255, 154, 31), 5, 3); } }
  /* inimigos */
  for (i = 0; i < L->nen; i++) { Enemy *e = &L->en[i]; float off, cy, ex, ez;
    if (e->dead) { e->deadt -= dt; continue; }
    e->t += dt * e->spd; off = sinf(e->t) * e->range;
    if (e->axis == 0) e->pos.x = e->bx + off; else e->pos.z = e->bz + off;
    e->pos.y = e->y + (e->kind == E_FROG ? fmaxf(0, sinf(e->t * 1.6f)) * 1.5f : (e->kind == E_BEE ? .7f + sinf(g->t * 2.3f + i) * .45f : 0));
    cy = e->pos.y; ex = p->pos.x - e->pos.x; ez = p->pos.z - e->pos.z;
    if (p->spin > 0 && ex * ex + ez * ez < 3.6f && fabsf(p->pos.y - cy) < 1.8f) { e->dead = 1; e->deadt = .5f; game_burst(g, e->pos, RGB(232, 54, 63), 10, 5); continue; }
    if (ex * ex + ez * ez < 1.0f && p->pos.y < cy + 1.15f && p->pos.y > cy - 1.4f) {
      if (p->vel.y < 0 && p->pos.y > cy + .5f && e->kind != E_SPIKY) { e->dead = 1; e->deadt = .5f; p->vel.y = in->jumpHeld ? 13 : 9.5f; p->cut = 0; game_burst(g, e->pos, RGB(232, 54, 63), 10, 5); }
      else damage(g, e->pos.x);
    } }
  /* espinhos */
  for (i = 0; i < L->nsp; i++) { Spike *s = &L->sp[i];
    if (p->pos.x + .25f > s->x0 && p->pos.x - .25f < s->x1 && p->pos.z + .25f > s->z0 && p->pos.z - .25f < s->z1 && p->pos.y < s->y + .75f && p->pos.y > s->y - 1) damage(g, (s->x0 + s->x1) / 2); }
  /* molas */
  for (i = 0; i < L->nspr; i++) { Spring *s = &L->spr[i]; float dx = p->pos.x - s->x, dz = p->pos.z - s->z;
    s->t = fmaxf(0, s->t - dt * 3);
    if (dx * dx + dz * dz < 1 && p->pos.y < s->y + .55f && p->pos.y > s->y - .4f && p->vel.y <= 0) { p->vel.y = 19.5f; p->cut = 0; s->t = 1; p->sq = 1.25f; } }
  /* checkpoints */
  for (i = 0; i < L->ncp; i++) { Checkpoint *c = &L->cp[i];
    if (!c->on && p->pos.z < c->z + .5f && fabsf(p->pos.y - c->y) < 3) { c->on = 1; p->cp = i; game_msg(g, "CHECKPOINT!", 1); game_burst(g, v3(c->x, c->y + 2.7f, c->z), RGB(53, 230, 180), 12, 5); } }
  /* baus e tuneis */
  for (i = 0; i < L->nch; i++) { Chest *c = &L->ch[i]; float dx = p->pos.x - c->x, dz = p->pos.z - c->z;
    if (!c->opened) { if (dx * dx + dz * dz < 2.2f && fabsf(p->pos.y - c->y) < 1.6f) open_chest(g, c); }
    else if (c->open < 1) c->open = fminf(1, c->open + dt * 3); }
  for (i = 0; i < L->ntun; i++) { Tunnel *t = &L->tun[i];
    if (!t->seen && p->pos.z < t->z + t->len / 2 + 9 && p->pos.z > t->z) { t->seen = 1; game_msg(g, "SEGURE O BOTAO DE AGACHAR!", 2.6f); } }
  /* portal */
  { float dx = p->pos.x - L->portal.x, dy = p->pos.y + .8f - (L->portal.y + 2.3f), dz = p->pos.z - L->portal.z;
    if (dx * dx + dy * dy + dz * dz < 3.6f) win(g); }
}

static void part_step(Game *g, float dt) {
  int i;
  for (i = 0; i < MAXPART; i++) { Part *q = &g->part[i]; if (q->life <= 0) continue; q->life -= dt; q->v.y -= 9 * dt; q->p.x += q->v.x * dt; q->p.y += q->v.y * dt; q->p.z += q->v.z * dt; }
}

void game_step(Game *g, const Input *in, float dt) {
  part_step(g, dt);
  switch (g->state) {
    case ST_MENU:
      if (in->left) g->charId = (g->charId + 2) % 3;
      if (in->right) g->charId = (g->charId + 1) % 3;
      if (in->up) g->levelSel = (g->levelSel + TOTAL - 1) % TOTAL;
      if (in->down) g->levelSel = (g->levelSel + 1) % TOTAL;
      g->t += dt;
      if (in->ok) game_start(g, g->levelSel);
      break;
    case ST_PLAY:
      if (in->start) { g->state = ST_PAUSE; break; }
      play_step(g, in, dt);
      break;
    case ST_PAUSE:
      if (in->start || in->ok) g->state = ST_PLAY;
      if (in->spin) g->state = ST_MENU;
      break;
    case ST_END:
      g->endT += dt; g->t += dt; g->fwT -= dt;
      g->camYaw += dt * .45f;
      if (g->fwT <= 0) { g->fwT = .3f; game_burst(g, v3(g->p.pos.x + (float)((g->rng >> 4) % 100 - 50) * .1f, g->p.pos.y + 4, g->p.pos.z - 2), RGB(255, 210 - (int)(g->endT * 7) % 120, 80 + (int)(g->endT * 40) % 170), 24, 9); g->rng = g->rng * 1664525u + 1013904223u; }
      if (g->li == TOTAL - 1 && g->endT > 5) g->state = ST_CREDITS;
      if (g->endT > .8f) {
        if (in->ok) { if (g->li < TOTAL - 1) { g->levelSel = g->li + 1; game_start(g, g->li + 1); } else g->state = ST_CREDITS; }
        if (in->spin) g->state = ST_MENU;
      }
      break;
    case ST_CREDITS:
      g->endT += dt;
      if (in->ok && g->endT > 6) g->state = ST_MENU;
      break;
  }
}
