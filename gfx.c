#include "gfx.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAXQ 3600
#define NEAR 0.35f
#define FOGN 40.0f
#define FOGF 110.0f

typedef struct { float x[3], y[3], d; uint32_t c; } Q;
static Q q[MAXQ];
static int nq;
static V3 ce, cr, cu, cf;
static float foc, cx0, cy0, sw, sh, bias;
static uint32_t fogc;

/* ---------- matematica ---------- */
Aff aff_id(void) { Aff a = {{1,0,0,0, 0,1,0,0, 0,0,1,0}}; return a; }
Aff aff_t(float x, float y, float z) { Aff a = {{1,0,0,x, 0,1,0,y, 0,0,1,z}}; return a; }
Aff aff_s(float x, float y, float z) { Aff a = {{x,0,0,0, 0,y,0,0, 0,0,z,0}}; return a; }
Aff aff_ry(float t) { float c = cosf(t), s = sinf(t); Aff a = {{c,0,s,0, 0,1,0,0, -s,0,c,0}}; return a; }
Aff aff_rx(float t) { float c = cosf(t), s = sinf(t); Aff a = {{1,0,0,0, 0,c,-s,0, 0,s,c,0}}; return a; }
Aff aff_rz(float t) { float c = cosf(t), s = sinf(t); Aff a = {{c,-s,0,0, s,c,0,0, 0,0,1,0}}; return a; }
Aff aff_mul(Aff a, Aff b) {
  Aff r; int i, j;
  for (i = 0; i < 3; i++) {
    for (j = 0; j < 3; j++)
      r.m[i*4+j] = a.m[i*4+0]*b.m[0*4+j] + a.m[i*4+1]*b.m[1*4+j] + a.m[i*4+2]*b.m[2*4+j];
    r.m[i*4+3] = a.m[i*4+0]*b.m[3] + a.m[i*4+1]*b.m[7] + a.m[i*4+2]*b.m[11] + a.m[i*4+3];
  }
  return r;
}
V3 aff_pt(const Aff *a, V3 p) {
  return v3(a->m[0]*p.x + a->m[1]*p.y + a->m[2]*p.z + a->m[3],
            a->m[4]*p.x + a->m[5]*p.y + a->m[6]*p.z + a->m[7],
            a->m[8]*p.x + a->m[9]*p.y + a->m[10]*p.z + a->m[11]);
}
static V3 sub(V3 a, V3 b) { return v3(a.x-b.x, a.y-b.y, a.z-b.z); }
static float dot(V3 a, V3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static V3 cross(V3 a, V3 b) { return v3(a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x); }
static V3 norm(V3 a) { float l = sqrtf(dot(a, a)); if (l < 1e-9f) return v3(0,1,0); return v3(a.x/l, a.y/l, a.z/l); }

/* ---------- cena ---------- */
void gfx_begin(uint32_t top, uint32_t bot, uint32_t fog) {
  nq = 0; bias = 0; fogc = fog; sw = (float)be_w(); sh = (float)be_h();
  be_clear(top, bot);
}
void gfx_camera(V3 eye, V3 target, float fov) {
  ce = eye;
  cf = norm(sub(target, eye));
  cr = norm(cross(cf, v3(0,1,0)));
  cu = cross(cr, cf);
  foc = (sh * 0.5f) / tanf(fov * 0.5f * 3.14159265f / 180.0f);
  cx0 = sw * 0.5f; cy0 = sh * 0.5f;
}
void gfx_bias(float b) { bias = b; }
int gfx_tricount(void) { return nq; }

static uint32_t shade(uint32_t c, float lam, float depth) {
  float k = 0.52f + 0.48f * lam, t = (depth - FOGN) / (FOGF - FOGN);
  float r = ((c >> 16) & 255) * k, g = ((c >> 8) & 255) * k, b = (c & 255) * k;
  float fr = (fogc >> 16) & 255, fg = (fogc >> 8) & 255, fb = fogc & 255;
  if (t < 0) t = 0; if (t > 1) t = 1;
  r += (fr - r) * t; g += (fg - g) * t; b += (fb - b) * t;
  if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

void gfx_tri(V3 a, V3 b, V3 c, uint32_t col) {
  static const V3 L = { -0.40f, 0.80f, 0.45f };
  V3 n = cross(sub(b, a), sub(c, a));
  float nl = sqrtf(dot(n, n)), lam, vx[3], vy[3], vz[3], px[5], py[5], pz[5], dmax = 0;
  V3 p[3]; int i, j, m = 0;
  if (nl < 1e-9f) return;
  n = v3(n.x/nl, n.y/nl, n.z/nl);
  lam = fabsf(dot(n, v3(L.x*0.7f, L.y*0.7f, L.z*0.7f)));
  if (lam > 1) lam = 1;
  p[0] = a; p[1] = b; p[2] = c;
  for (i = 0; i < 3; i++) {
    V3 r = sub(p[i], ce);
    vx[i] = dot(r, cr); vy[i] = dot(r, cu); vz[i] = dot(r, cf);
  }
  for (i = 0; i < 3; i++) {
    int ina, inb; j = (i + 1) % 3;
    ina = vz[i] >= NEAR; inb = vz[j] >= NEAR;
    if (ina) { px[m] = vx[i]; py[m] = vy[i]; pz[m] = vz[i]; m++; }
    if (ina != inb) {
      float t = (NEAR - vz[i]) / (vz[j] - vz[i]);
      px[m] = vx[i] + (vx[j]-vx[i]) * t; py[m] = vy[i] + (vy[j]-vy[i]) * t; pz[m] = NEAR; m++;
    }
  }
  if (m < 3) return;
  for (i = 0; i < m; i++) { px[i] = cx0 + px[i] / pz[i] * foc; py[i] = cy0 - py[i] / pz[i] * foc; if (pz[i] > dmax) dmax = pz[i]; }
  if (dmax > FOGF) return;
  for (i = 1; i + 1 < m; i++) {
    float mnx = px[0], mxx = px[0], mny = py[0], mxy = py[0];
    Q *o;
    if (px[i] < mnx) mnx = px[i]; if (px[i+1] < mnx) mnx = px[i+1];
    if (px[i] > mxx) mxx = px[i]; if (px[i+1] > mxx) mxx = px[i+1];
    if (py[i] < mny) mny = py[i]; if (py[i+1] < mny) mny = py[i+1];
    if (py[i] > mxy) mxy = py[i]; if (py[i+1] > mxy) mxy = py[i+1];
    if (mxx < 0 || mnx > sw || mxy < 0 || mny > sh) continue;
    if (nq >= MAXQ) return;
    o = &q[nq++];
    o->x[0] = px[0]; o->y[0] = py[0]; o->x[1] = px[i]; o->y[1] = py[i]; o->x[2] = px[i+1]; o->y[2] = py[i+1];
    o->d = dmax + bias; o->c = shade(col, lam, dmax);
  }
}
void gfx_quad(V3 a, V3 b, V3 c, V3 d, uint32_t rgb) { gfx_tri(a, b, c, rgb); gfx_tri(a, c, d, rgb); }

static int cmpq(const void *a, const void *b) {
  float da = ((const Q *)a)->d, db = ((const Q *)b)->d;
  return da < db ? 1 : (da > db ? -1 : 0);
}
void gfx_end(void) {
  int i;
  qsort(q, (size_t)nq, sizeof(Q), cmpq);
  for (i = 0; i < nq; i++) be_tri(q[i].x[0], q[i].y[0], q[i].x[1], q[i].y[1], q[i].x[2], q[i].y[2], q[i].c);
}

/* ---------- malhas ---------- */
#define SPH_MAX 64
static float sphv[2][SPH_MAX][3];
static int sphN[2] = { 8, 6 }, sphS[2] = { 6, 4 }, sphInit = 0;
static void sph_init(void) {
  int k, i, j;
  for (k = 0; k < 2; k++)
    for (i = 0; i <= sphS[k]; i++)
      for (j = 0; j <= sphN[k]; j++) {
        float ph = 3.14159265f * i / sphS[k], th = 6.2831853f * j / sphN[k];
        int id = i * (sphN[k] + 1) + j;
        sphv[k][id][0] = sinf(ph) * cosf(th); sphv[k][id][1] = cosf(ph); sphv[k][id][2] = sinf(ph) * sinf(th);
      }
  sphInit = 1;
}
void mesh_sphere(const Aff *A, uint32_t col, int low) {
  int k = low ? 1 : 0, i, j, N, S;
  if (!sphInit) sph_init();
  N = sphN[k]; S = sphS[k];
  for (i = 0; i < S; i++)
    for (j = 0; j < N; j++) {
      int i0 = i * (N + 1) + j, i1 = i0 + 1, i2 = (i + 1) * (N + 1) + j + 1, i3 = (i + 1) * (N + 1) + j;
      V3 a = aff_pt(A, v3(sphv[k][i0][0], sphv[k][i0][1], sphv[k][i0][2]));
      V3 b = aff_pt(A, v3(sphv[k][i1][0], sphv[k][i1][1], sphv[k][i1][2]));
      V3 c = aff_pt(A, v3(sphv[k][i2][0], sphv[k][i2][1], sphv[k][i2][2]));
      V3 d = aff_pt(A, v3(sphv[k][i3][0], sphv[k][i3][1], sphv[k][i3][2]));
      gfx_tri(a, b, c, col); gfx_tri(a, c, d, col);
    }
}
void mesh_box(const Aff *A, uint32_t col) {
  V3 c[8]; int i;
  for (i = 0; i < 8; i++) c[i] = aff_pt(A, v3((i & 1) ? .5f : -.5f, (i & 2) ? .5f : -.5f, (i & 4) ? .5f : -.5f));
  gfx_quad(c[2], c[3], c[7], c[6], col); /* topo */
  gfx_quad(c[4], c[5], c[7], c[6], col); /* frente (+z) */
  gfx_quad(c[0], c[1], c[3], c[2], col); /* tras */
  gfx_quad(c[0], c[2], c[6], c[4], col); /* esquerda */
  gfx_quad(c[1], c[3], c[7], c[5], col); /* direita */
}
void mesh_cone(const Aff *A, uint32_t col, int seg) {
  int i; V3 ap = aff_pt(A, v3(0, 1, 0));
  for (i = 0; i < seg; i++) {
    float a0 = 6.2831853f * i / seg, a1 = 6.2831853f * (i + 1) / seg;
    gfx_tri(ap, aff_pt(A, v3(cosf(a0), 0, sinf(a0))), aff_pt(A, v3(cosf(a1), 0, sinf(a1))), col);
  }
}
void mesh_cyl(const Aff *A, uint32_t col, int seg) {
  int i; V3 top = aff_pt(A, v3(0, 1, 0));
  for (i = 0; i < seg; i++) {
    float a0 = 6.2831853f * i / seg, a1 = 6.2831853f * (i + 1) / seg;
    V3 b0 = aff_pt(A, v3(cosf(a0), 0, sinf(a0))), b1 = aff_pt(A, v3(cosf(a1), 0, sinf(a1)));
    V3 t0 = aff_pt(A, v3(cosf(a0), 1, sinf(a0))), t1 = aff_pt(A, v3(cosf(a1), 1, sinf(a1)));
    gfx_quad(b0, b1, t1, t0, col);
    gfx_tri(top, t0, t1, col);
  }
}
void mesh_octa(const Aff *A, uint32_t col) {
  V3 px = aff_pt(A, v3(1,0,0)), nx = aff_pt(A, v3(-1,0,0)), py = aff_pt(A, v3(0,1,0)), ny = aff_pt(A, v3(0,-1,0)), pz = aff_pt(A, v3(0,0,1)), nz = aff_pt(A, v3(0,0,-1));
  gfx_tri(py, px, pz, col); gfx_tri(py, pz, nx, col); gfx_tri(py, nx, nz, col); gfx_tri(py, nz, px, col);
  gfx_tri(ny, pz, px, col); gfx_tri(ny, nx, pz, col); gfx_tri(ny, nz, nx, col); gfx_tri(ny, px, nz, col);
}

/* ---------- 2D ---------- */
void gfx_rect(int x, int y, int w, int h, uint32_t rgb) { be_rect((float)x, (float)y, (float)w, (float)h, rgb); }
