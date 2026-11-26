/* Pulo Selvagem - PS2: camada grafica portatil (projecao, recorte, ordenacao, malhas) */
#ifndef GFX_H
#define GFX_H
#include <stdint.h>

typedef struct { float x, y, z; } V3;
typedef struct { float m[12]; } Aff; /* x'=m0*x+m1*y+m2*z+m3 ; y'=m4.. ; z'=m8.. */

static inline V3 v3(float x, float y, float z) { V3 v; v.x = x; v.y = y; v.z = z; return v; }
Aff aff_id(void);
Aff aff_mul(Aff a, Aff b); /* aplica b e depois a */
Aff aff_t(float x, float y, float z);
Aff aff_s(float x, float y, float z);
Aff aff_ry(float a);
Aff aff_rx(float a);
Aff aff_rz(float a);
V3 aff_pt(const Aff *a, V3 p);

#define RGB(r, g, b) ((((uint32_t)(r)) << 16) | (((uint32_t)(g)) << 8) | ((uint32_t)(b)))

/* ---- cena 3D ---- */
void gfx_begin(uint32_t skyTop, uint32_t skyBot, uint32_t fog);
void gfx_camera(V3 eye, V3 target, float fovDeg);
void gfx_bias(float b);           /* soma na chave de ordenacao (agua = desenhar primeiro) */
void gfx_tri(V3 a, V3 b, V3 c, uint32_t rgb);
void gfx_quad(V3 a, V3 b, V3 c, V3 d, uint32_t rgb);
void gfx_end(void);
int  gfx_tricount(void);

/* ---- malhas (unidade transformada por A) ---- */
void mesh_box(const Aff *A, uint32_t rgb);              /* cubo [-.5,.5] */
void mesh_sphere(const Aff *A, uint32_t rgb, int lowpoly);
void mesh_cone(const Aff *A, uint32_t rgb, int seg);    /* base y=0 raio 1, altura 1 */
void mesh_cyl(const Aff *A, uint32_t rgb, int seg);     /* y 0..1, raio 1 */
void mesh_octa(const Aff *A, uint32_t rgb);

/* ---- 2D (HUD) ---- */
void gfx_rect(int x, int y, int w, int h, uint32_t rgb);
void gfx_text(int x, int y, int scale, uint32_t rgb, const char *s);
int  gfx_text_w(int scale, const char *s);

/* ---- backend (be_ps2.c / be_host.c) ---- */
void be_init(void);
int  be_w(void);
int  be_h(void);
void be_clear(uint32_t top, uint32_t bottom);
void be_tri(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t rgb);
void be_rect(float x, float y, float w, float h, uint32_t rgb);
void be_flip(void);
#endif
