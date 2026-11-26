/* Backend grafico do PS2 usando gsKit (ps2dev).  NAO TESTADO em hardware. */
#include <kernel.h>
#include <gsKit.h>
#include <dmaKit.h>
#include "gfx.h"

static GSGLOBAL *gs;
#define COL(c) GS_SETREG_RGBAQ(((c) >> 16) & 255, ((c) >> 8) & 255, (c) & 255, 0x80, 0x00)

void be_init(void) {
  /* pools grandes: ~4000 triangulos gouraud por quadro */
  gs = gsKit_init_global_custom(GS_RENDER_QUEUE_OS_POOLSIZE + GS_RENDER_QUEUE_OS_POOLSIZE / 2, GS_RENDER_QUEUE_PER_POOLSIZE);
  gs->PSM = GS_PSM_CT24;
  gs->PSMZ = GS_PSMZ_16S;
  gs->ZBuffering = GS_SETTING_OFF;       /* usamos ordenacao do pintor */
  gs->DoubleBuffering = GS_SETTING_ON;
  gs->PrimAlphaEnable = GS_SETTING_OFF;
  gs->Width = 640;
  gs->Height = (gs->Mode == GS_MODE_PAL) ? 512 : 448;
  dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
  dmaKit_chan_init(DMA_CHANNEL_GIF);
  gsKit_init_screen(gs);
  gsKit_mode_switch(gs, GS_ONESHOT);
}
int be_w(void) { return gs->Width; }
int be_h(void) { return gs->Height; }
int be_is_pal(void) { return gs->Mode == GS_MODE_PAL; }

void be_clear(uint32_t top, uint32_t bottom) {
  gsKit_clear(gs, GS_SETREG_RGBAQ(0, 0, 0, 0x80, 0));
  gsKit_prim_quad_gouraud(gs, 0, 0, (float)gs->Width, 0, 0, (float)gs->Height, (float)gs->Width, (float)gs->Height, 1,
                          COL(top), COL(top), COL(bottom), COL(bottom));
}
void be_tri(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t rgb) {
  /* o GS tem faixa de coordenadas limitada: descarta triangulos absurdamente grandes */
  if (x1 < -1500 || x1 > 2100 || x2 < -1500 || x2 > 2100 || x3 < -1500 || x3 > 2100) return;
  if (y1 < -1500 || y1 > 2000 || y2 < -1500 || y2 > 2000 || y3 < -1500 || y3 > 2000) return;
  gsKit_prim_triangle_gouraud(gs, x1, y1, x2, y2, x3, y3, 2, COL(rgb), COL(rgb), COL(rgb));
}
void be_rect(float x, float y, float w, float h, uint32_t rgb) {
  gsKit_prim_sprite(gs, x, y, x + w, y + h, 1, COL(rgb));
}
void be_flip(void) {
  gsKit_queue_exec(gs);
  gsKit_sync_flip(gs);
}
