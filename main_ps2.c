/* Pulo Selvagem - PS2: ponto de entrada, controle (libpad) e laco principal. NAO TESTADO em hardware. */
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <string.h>
#include <libpad.h>
#include "game.h"
#include "scene.h"

int be_is_pal(void);
static char padBuf[256] __attribute__((aligned(64)));
static Game G;

static void pad_setup(void) {
  int port = 0, slot = 0, ret, i;
  SifInitRpc(0);
  SifLoadModule("rom0:SIO2MAN", 0, NULL);
  SifLoadModule("rom0:PADMAN", 0, NULL);
  padInit(0);
  padPortOpen(port, slot, padBuf);
  for (i = 0; i < 200; i++) { ret = padGetState(port, slot); if (ret == PAD_STATE_STABLE || ret == PAD_STATE_FINDCTP1) break; }
  /* liga modo analogico (DualShock) */
  padSetMainMode(port, slot, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);
}

static float axis(int v) { float f = (v - 128) / 128.0f; return (f > -.2f && f < .2f) ? 0 : f; }

int main(void) {
  struct padButtonStatus b; unsigned prev = 0; float dt;
  pad_setup();
  be_init();
  game_init(&G);
  dt = be_is_pal() ? 1.0f / 50 : 1.0f / 60;
  for (;;) {
    Input in; unsigned cur = 0, edge;
    memset(&in, 0, sizeof in);
    if (padGetState(0, 0) == PAD_STATE_STABLE && padRead(0, 0, &b) != 0) {
      cur = 0xffff ^ b.btns;
      in.mx = axis(b.ljoy_h); in.mz = axis(b.ljoy_v);
      in.camx = axis(b.rjoy_h);
      if (cur & PAD_LEFT) in.mx = -1;  if (cur & PAD_RIGHT) in.mx = 1;
      if (cur & PAD_UP) in.mz = -1;    if (cur & PAD_DOWN) in.mz = 1;
      if (cur & PAD_L1) in.camx = -1;  if (cur & PAD_R1) in.camx = 1;
    }
    edge = cur & ~prev; prev = cur;
    in.jump = (edge & PAD_CROSS) != 0; in.jumpHeld = (cur & PAD_CROSS) != 0;
    in.ok = in.jump;
    in.spin = (edge & PAD_SQUARE) != 0;
    in.crouch = (cur & (PAD_CIRCLE | PAD_L2)) != 0;
    in.start = (edge & PAD_START) != 0;
    in.left = (edge & PAD_LEFT) != 0; in.right = (edge & PAD_RIGHT) != 0;
    in.up = (edge & PAD_UP) != 0; in.down = (edge & PAD_DOWN) != 0;
    game_step(&G, &in, dt);
    scene_draw(&G);
    be_flip();
  }
  return 0;
}
