#include "scene.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static uint32_t mix(uint32_t a, uint32_t b, float t) {
  int r = (int)(((a >> 16) & 255) * (1 - t) + ((b >> 16) & 255) * t), g = (int)(((a >> 8) & 255) * (1 - t) + ((b >> 8) & 255) * t), bl = (int)((a & 255) * (1 - t) + (b & 255) * t);
  return RGB(r, g, bl);
}
static void sph(float x, float y, float z, float sx, float sy, float sz, uint32_t c, int lo) { Aff A = aff_mul(aff_t(x, y, z), aff_s(sx, sy, sz)); mesh_sphere(&A, c, lo); }
static void box(float x, float y, float z, float sx, float sy, float sz, uint32_t c) { Aff A = aff_mul(aff_t(x, y, z), aff_s(sx, sy, sz)); mesh_box(&A, c); }
static void cone(float x, float y, float z, float r, float h, uint32_t c, int seg) { Aff A = aff_mul(aff_t(x, y, z), aff_s(r, h, r)); mesh_cone(&A, c, seg); }
static int near_(const Game *g, float x, float z, float r) { float dz = z - g->p.pos.z, dx = x - g->p.pos.x; return dz < r && dz > -r * 1.4f && dx * dx < r * r; }

static void draw_char(int id, V3 pos, float yaw, float t, float sq, float ck, int moving, int dance, float danceT, int blink) {
  static const uint32_t FUR[3] = { RGB(255, 122, 24), RGB(196, 140, 84), RGB(150, 150, 160) };
  static const uint32_t BEL[3] = { RGB(255, 230, 200), RGB(255, 240, 220), RGB(235, 235, 240) };
  uint32_t fur = FUR[id], bel = BEL[id], sh = RGB(40, 40, 60);
  float bob = moving ? sinf(t * 14) * .08f : sinf(t * 2.5f) * .03f, ph = moving ? sinf(t * 14) : 0, jump = 0, spinA = 0;
  Aff M; V3 o;
  if (dance) {
    if (id == 0) { float a = fmodf(danceT * 3, 6.2832f); jump = fabsf(sinf(danceT * 3)) * 1.6f; spinA = a; }
    else if (id == 1) { jump = fabsf(sinf(danceT * 5)) * .7f; }
    else { spinA = danceT * 8; jump = .2f; }
  }
  M = aff_mul(aff_t(pos.x, pos.y + jump, pos.z), aff_ry(yaw + spinA));
  M = aff_mul(M, aff_s(1, sq * ck, 1));
  #define P(x, y, z) (o = aff_pt(&M, v3(x, y, z)))
  /* corpo */
  P(0, .78f + bob, 0); sph(o.x, o.y, o.z, .46f, .5f * sq * ck, .4f, fur, 1);
  P(0, .72f + bob, .12f); sph(o.x, o.y, o.z, .3f, .36f * ck, .2f, bel, 1);
  /* cabeca */
  P(0, 1.42f + bob, 0); sph(o.x, o.y, o.z, .48f, .44f * ck, .44f, fur, 0);
  P(0, 1.34f + bob, .3f); sph(o.x, o.y, o.z, .26f, .2f, .18f, bel, 1);
  P(0, 1.38f + bob, .46f); sph(o.x, o.y, o.z, .08f, .06f, .06f, sh, 1);
  /* olhos */
  P(-.17f, 1.52f + bob, .36f); sph(o.x, o.y, o.z, .13f, blink ? .02f : .15f, .08f, RGB(255, 255, 255), 1);
  P(.17f, 1.52f + bob, .36f); sph(o.x, o.y, o.z, .13f, blink ? .02f : .15f, .08f, RGB(255, 255, 255), 1);
  if (!blink) { P(-.17f, 1.52f + bob, .42f); sph(o.x, o.y, o.z, .05f, .07f, .04f, sh, 1); P(.17f, 1.52f + bob, .42f); sph(o.x, o.y, o.z, .05f, .07f, .04f, sh, 1); }
  /* orelhas */
  if (id == 1) { P(-.5f, 1.4f + bob, 0); sph(o.x, o.y, o.z, .16f, .34f, .2f, RGB(110, 70, 40), 1); P(.5f, 1.4f + bob, 0); sph(o.x, o.y, o.z, .16f, .34f, .2f, RGB(110, 70, 40), 1); }
  else { P(-.28f, 1.8f + bob, 0); cone(o.x, o.y, o.z, .17f, .42f, fur, 4); P(.28f, 1.8f + bob, 0); cone(o.x, o.y, o.z, .17f, .42f, fur, 4); }
  /* extras */
  if (id == 0) { P(0, 1.62f + bob, .28f); box(o.x, o.y, o.z, .62f, .12f, .12f, RGB(40, 200, 220)); }
  if (id == 1) { P(0, 1.8f + bob, -.05f); box(o.x, o.y, o.z, .62f, .14f, .5f, RGB(230, 60, 60)); }
  if (id == 2) { P(0, 1.68f + bob, 0); box(o.x, o.y, o.z, .98f, .08f, .1f, RGB(60, 60, 80)); P(-.5f, 1.4f + bob, 0); sph(o.x, o.y, o.z, .12f, .2f, .2f, RGB(255, 79, 184), 1); P(.5f, 1.4f + bob, 0); sph(o.x, o.y, o.z, .12f, .2f, .2f, RGB(255, 79, 184), 1); }
  /* cauda */
  P(0, .7f + bob, -.5f + sinf(t * 6) * .0f); sph(o.x, o.y, o.z, .16f, .16f, .4f, id == 0 ? RGB(255, 240, 230) : fur, 1);
  /* bracos e pernas */
  P(-.52f, .85f + bob, ph * .15f); sph(o.x, o.y, o.z, .14f, .3f, .14f, fur, 1);
  P(.52f, .85f + bob, -ph * .15f); sph(o.x, o.y, o.z, .14f, .3f, .14f, fur, 1);
  P(-.2f, .2f, ph * .25f); box(o.x, o.y, o.z + .06f, .26f, .26f, .46f, sh);
  P(.2f, .2f, -ph * .25f); box(o.x, o.y, o.z + .06f, .26f, .26f, .46f, sh);
  #undef P
}

static void draw_enemy(const Enemy *e, float t, int idx) {
  V3 p = e->pos; float s = e->dead ? (e->deadt > 0 ? e->deadt * 2 : 0) : 1;
  if (s <= 0) return;
  switch (e->kind) {
    case E_MUSH: sph(p.x, p.y + .45f, p.z, .5f * s, .32f * s, .5f * s, RGB(232, 54, 63), 1); box(p.x, p.y + .2f, p.z, .3f, .4f, .3f, RGB(240, 230, 210)); break;
    case E_FROG: sph(p.x, p.y + .5f, p.z, .55f * s, .45f * s, .55f * s, RGB(70, 190, 70), 1); sph(p.x - .2f, p.y + .95f, p.z + .2f, .14f, .14f, .14f, RGB(255, 255, 255), 1); sph(p.x + .2f, p.y + .95f, p.z + .2f, .14f, .14f, .14f, RGB(255, 255, 255), 1); break;
    case E_SPIKY: { Aff A = aff_mul(aff_t(p.x, p.y + .55f, p.z), aff_mul(aff_ry(t * 2 + idx), aff_s(.6f * s, .6f * s, .6f * s))); mesh_octa(&A, RGB(180, 60, 220)); } break;
    case E_SNAKE: sph(p.x, p.y + .3f, p.z, .35f * s, .25f * s, .8f * s, RGB(120, 190, 60), 1); sph(p.x, p.y + .45f, p.z + .7f, .2f, .18f, .22f, RGB(100, 170, 50), 1); break;
    default: sph(p.x, p.y + .2f, p.z, .3f * s, .26f * s, .34f * s, RGB(255, 210, 40), 1); box(p.x, p.y + .45f, p.z, .8f * s, .04f, .3f, RGB(220, 240, 255)); break;
  }
}

static void draw_world(const Game *g) {
  const Level *L = &g->L; const Theme *T = &THEMES[L->theme]; const Player *p = &g->p; int i; float t = g->t;
  uint32_t fogc = T->fog;
  /* agua */
  gfx_bias(1000);
  gfx_quad(v3(-120, -1.9f, p->pos.z + 90), v3(120, -1.9f, p->pos.z + 90), v3(120, -1.9f, p->pos.z - 130), v3(-120, -1.9f, p->pos.z - 130), T->water);
  gfx_bias(0);
  for (i = 0; i < L->nbox; i++) { const Box *b = &L->box[i];
    float zc = (b->z0 + b->z1) * .5f; float hl = (b->z1 - b->z0) * .5f; float dz = zc - p->pos.z;
    if (dz - hl > 8 || dz + hl < -95) continue;
    {
      float cx = (b->x0 + b->x1) * .5f, cy = (b->y0 + b->y1) * .5f, sx = b->x1 - b->x0, sy = b->y1 - b->y0, sz = b->z1 - b->z0;
      switch (b->kind) {
        case K_WALL: continue;
        case K_TUN: box(cx, cy, zc, sx, sy, sz, RGB(120, 90, 60)); continue;
        case K_RAFT: box(cx, cy, zc, sx, sy, sz, RGB(150, 100, 56)); continue;
        case K_BRIDGE: box(cx, cy, zc, sx, sy, sz, RGB(140, 98, 58)); continue;
        case K_STONE: box(cx, cy, zc, sx, sy, sz, T->dirt); box(cx, b->y1 - .08f, zc, sx, .16f, sz, mix(T->grass, RGB(120, 120, 120), .35f)); continue;
        default: box(cx, cy, zc, sx, sy, sz, T->dirt); box(cx, b->y1 - .1f, zc, sx, .2f, sz, T->grass); break;
      }
    }
  }
  for (i = 0; i < L->ntree; i++) { const Tree *tr = &L->tree[i]; float dz = tr->z - p->pos.z;
    if (dz > 6 || dz < -75) continue;
    box(tr->x, 1.5f * tr->s, tr->z, .5f * tr->s, 3 * tr->s, .5f * tr->s, T->trunk);
    cone(tr->x, 2.2f * tr->s, tr->z, 1.7f * tr->s, 2.6f * tr->s, T->crown, 5);
    if (tr->type) cone(tr->x, 3.6f * tr->s, tr->z, 1.2f * tr->s, 2.0f * tr->s, mix(T->crown, RGB(255, 255, 255), .12f), 5);
  }
  for (i = 0; i < L->ngem; i++) { const Gem *q = &L->gem[i]; Aff A;
    if (q->got || !near_(g, q->x, q->z, 70)) continue;
    A = aff_mul(aff_t(q->x, q->y + sinf(t * 3 + i) * .12f, q->z), aff_mul(aff_ry(t * 2.4f + i), aff_s(.32f, .42f, .32f)));
    mesh_octa(&A, RGB(255, 154, 31));
  }
  for (i = 0; i < L->nsp; i++) { const Spike *s = &L->sp[i]; float x, cz = (s->z0 + s->z1) * .5f;
    if (!near_(g, 0, cz, 70)) continue;
    for (x = s->x0 + .3f; x < s->x1; x += .6f) { cone(x, s->y, cz - .4f, .26f, .75f, RGB(210, 210, 225), 4); cone(x, s->y, cz + .4f, .26f, .75f, RGB(210, 210, 225), 4); }
  }
  for (i = 0; i < L->nspr; i++) { const Spring *s = &L->spr[i];
    if (!near_(g, s->x, s->z, 70)) continue;
    box(s->x, s->y + .15f, s->z, 1.2f, .3f, 1.2f, RGB(60, 60, 80)); box(s->x, s->y + .35f + s->t * -.1f, s->z, 1.0f, .16f, 1.0f, RGB(255, 79, 184));
  }
  for (i = 0; i < L->ncp; i++) { const Checkpoint *c = &L->cp[i];
    if (!near_(g, c->x, c->z, 70)) continue;
    box(c->x, c->y + 1.2f, c->z, .12f, 2.4f, .12f, RGB(200, 200, 210)); box(c->x + .45f, c->y + 2.3f, c->z, .8f, .5f, .05f, c->on ? RGB(53, 230, 180) : RGB(230, 70, 70));
  }
  for (i = 0; i < L->nch; i++) { const Chest *c = &L->ch[i];
    if (!near_(g, c->x, c->z, 70)) continue;
    box(c->x, c->y + .3f, c->z, 1, .6f, .7f, RGB(150, 90, 40));
    box(c->x, c->y + .7f + c->open * .35f, c->z - c->open * .2f, 1.04f, .22f, .74f, c->opened ? RGB(255, 210, 63) : RGB(180, 110, 50));
    if (!c->opened) box(c->x, c->y + .45f, c->z + .36f, .16f, .2f, .06f, RGB(255, 210, 63));
  }
  for (i = 0; i < L->nen; i++) if (near_(g, L->en[i].bx, L->en[i].bz, 70)) draw_enemy(&L->en[i], t, i);
  { /* portal */
    const V3 *pt = &L->portal; Aff A = aff_mul(aff_t(pt->x, pt->y + 2.3f, pt->z), aff_mul(aff_rz(t * 1.5f), aff_s(1.7f, 1.7f, .3f)));
    box(pt->x - 2.2f, pt->y + 1.5f, pt->z, .5f, 3, .5f, T->accent); box(pt->x + 2.2f, pt->y + 1.5f, pt->z, .5f, 3, .5f, T->accent);
    mesh_octa(&A, T->accent);
  }
  /* particulas */
  for (i = 0; i < MAXPART; i++) { const Part *q = &g->part[i]; if (q->life > 0) box(q->p.x, q->p.y, q->p.z, .16f, .16f, .16f, q->col); }
  (void)fogc;
}

static void bar(int x, int y, int w, int h, uint32_t c) { gfx_rect(x, y, w, h, c); }
static void ctext(int y, int sc, uint32_t c, const char *s) { gfx_text((be_w() - gfx_text_w(sc, s)) / 2, y, sc, c, s); }

static void hud(const Game *g) {
  char b[64]; int i;
  for (i = 0; i < g->p.hearts; i++) bar(24 + i * 30, 22, 22, 20, RGB(255, 77, 109));
  snprintf(b, sizeof b, "GEMAS %d/%d", g->gems, g->L.ngem); gfx_text(24, 56, 2, RGB(255, 190, 70), b);
  snprintf(b, sizeof b, "FASE %d/%d", g->li + 1, TOTAL); gfx_text(be_w() - 190, 22, 2, RGB(255, 255, 255), b);
  snprintf(b, sizeof b, "%d S", (int)g->time); gfx_text(be_w() - 190, 50, 2, RGB(220, 240, 255), b);
  if (g->p.shield > 0) gfx_text(24, 84, 2, RGB(120, 200, 255), "ESCUDO");
  if (g->p.boost > 0) gfx_text(24, 108, 2, RGB(255, 230, 90), "BOTAS");
  if (g->msgT > 0) ctext(120, 3, RGB(255, 255, 255), g->msg);
}

static void menu(const Game *g) {
  char b[64]; int i; float t = g->t;
  uint32_t cols[3] = { RGB(255, 122, 24), RGB(196, 140, 84), RGB(150, 150, 160) };
  be_clear(RGB(42, 157, 244), RGB(223, 246, 255));
  ctext(30, 6, RGB(255, 210, 60), "PULO SELVAGEM");
  ctext(90, 2, RGB(255, 255, 255), "ESCOLHA O PERSONAGEM - ESQ/DIR");
  for (i = 0; i < 3; i++) {
    int x = 130 + i * 190; bar(x, 140, 150, 130, i == g->charId ? RGB(255, 255, 255) : RGB(70, 90, 130)); bar(x + 8, 148, 134, 114, cols[i]);
    gfx_text(x + 20, 280, 3, i == g->charId ? RGB(255, 255, 255) : RGB(190, 200, 220), CHAR_NAME[i]);
  }
  snprintf(b, sizeof b, "FASE %d  %s", g->levelSel + 1, THEME_NAME[g->levelSel % 6]); ctext(330, 3, RGB(255, 255, 255), b);
  ctext(366, 2, RGB(255, 255, 255), "CIMA/BAIXO: FASE   X: JOGAR");
  snprintf(b, sizeof b, "PONTOS %d   FASES %d/%d   MELHOR %d", game_total_score(g), game_done_count(g), TOTAL, g->bestScore[g->levelSel]); ctext(396, 2, RGB(255, 230, 160), b);
  (void)t;
}

void scene_draw(const Game *g) {
  const Theme *T = &THEMES[g->L.theme]; char b[64]; float cd = 11, ch = 5.5f; V3 eye, tg;
  if (g->state == ST_MENU) { menu(g); return; }
  eye = v3(g->p.pos.x + sinf(g->camYaw) * cd, g->p.pos.y + ch, g->p.pos.z + cosf(g->camYaw) * cd);
  tg = v3(g->p.pos.x, g->p.pos.y + 1.4f, g->p.pos.z - 2);
  if (g->state == ST_END || g->state == ST_CREDITS) { eye = v3(g->p.pos.x + sinf(g->camYaw) * 7, g->p.pos.y + 3.2f, g->p.pos.z + cosf(g->camYaw) * 7); tg = v3(g->p.pos.x, g->p.pos.y + 1.3f, g->p.pos.z); }
  gfx_begin(T->skyTop, T->skyBot, T->fog);
  gfx_camera(eye, tg, 60);
  draw_world(g);
  { int moving = (g->p.vel.x * g->p.vel.x + g->p.vel.z * g->p.vel.z) > 1 && g->p.grounded; int blink = fmodf(g->t, 3.2f) < .12f;
    if (g->p.invul <= 0 || (int)(g->t * 16) % 2 == 0)
      draw_char(g->charId, g->p.pos, g->p.yaw + (g->p.spin > 0 ? g->p.spin * 12.5f : 0), g->t, g->p.sq, g->p.crouchK, moving, g->state == ST_END || g->state == ST_CREDITS, g->endT, blink); }
  gfx_end();
  if (g->state == ST_PLAY || g->state == ST_PAUSE) hud(g);
  if (g->state == ST_PAUSE) { ctext(190, 5, RGB(255, 255, 255), "PAUSA"); ctext(250, 2, RGB(255, 255, 255), "START: CONTINUAR   QUADRADO: MENU"); }
  if (g->state == ST_END) {
    static const char *DN[3] = { "CHISPA FAZ UM SALTO MORTAL!", "DOG UIVA DE ALEGRIA!", "GAT GIRA FELIZ!" };
    ctext(60, 4, RGB(255, 230, 90), "FASE COMPLETA!");
    ctext(110, 2, RGB(255, 255, 255), DN[g->charId]);
    if (g->endT > .8f) {
      snprintf(b, sizeof b, "ESTRELAS %d/3   PONTOS %d", g->stars, g->score); ctext(300, 3, RGB(255, 255, 255), b);
      snprintf(b, sizeof b, "GEMAS %d/%d  BAUS %d  MORTES %d", g->gems, g->L.ngem, g->chests, g->deaths); ctext(340, 2, RGB(220, 240, 255), b);
      ctext(390, 2, RGB(255, 255, 255), g->li < TOTAL - 1 ? "X: PROXIMA FASE   QUADRADO: MENU" : "X: CONTINUAR");
    }
  }
  if (g->state == ST_CREDITS) {
    static const char *CR[] = { "PARABENS!", "VOCE ZEROU O PULO SELVAGEM", "", "CHISPA  DOG  GAT", "", "UM JOGO FEITO COM CARINHO", "PARA O PS2", "", "OBRIGADO POR JOGAR!" };
    float y = 460 - g->endT * 40; int i;
    for (i = 0; i < 9; i++) if (y + i * 50 > -30 && y + i * 50 < 450) ctext((int)(y + i * 50), i < 2 ? 4 : 3, i < 2 ? RGB(255, 230, 90) : RGB(255, 255, 255), CR[i]);
    if (g->endT > 6) ctext(420, 2, RGB(255, 255, 255), "X: MENU");
  }
}
