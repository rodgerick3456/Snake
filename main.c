#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <stdlib.h>
#include <time.h>

PSP_MODULE_INFO("Snake", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define W 40
#define H 22
#define C 12
#define OY 8

static u32 *vram = (u32 *)0x44000000;
static int sx[W * H], sy[W * H], len, dir, fx, fy, score, dead;

static int exit_cb(int a, int b, void *c) { sceKernelExitGame(); return 0; }
static int cb_thread(SceSize s, void *p) {
    sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_cb, NULL));
    sceKernelSleepThreadCB();
    return 0;
}
static void setup_callbacks(void) {
    int t = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0);
    if (t >= 0) sceKernelStartThread(t, 0, 0);
}

static void rect(int x, int y, int w, int h, u32 c) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) vram[(y + j) * 512 + x + i] = c;
}

static void place_food(void) {
    int ok;
    do {
        ok = 1;
        fx = rand() % W;
        fy = rand() % H;
        for (int i = 0; i < len; i++)
            if (sx[i] == fx && sy[i] == fy) ok = 0;
    } while (!ok);
}

static void reset(void) {
    len = 3; dir = 1; score = 0; dead = 0;
    for (int i = 0; i < len; i++) { sx[i] = 10 - i; sy[i] = 10; }
    place_food();
}

int main(void) {
    SceCtrlData pad;
    int frame = 0;
    setup_callbacks();
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    srand(time(NULL));
    reset();

    while (1) {
        sceDisplayWaitVblankStart();
        sceCtrlPeekBufferPositive(&pad, 1);

        /* dir: 0=up 1=right 2=down 3=left */
        if (pad.Buttons & PSP_CTRL_UP    && dir != 2) dir = 0;
        if (pad.Buttons & PSP_CTRL_RIGHT && dir != 3) dir = 1;
        if (pad.Buttons & PSP_CTRL_DOWN  && dir != 0) dir = 2;
        if (pad.Buttons & PSP_CTRL_LEFT  && dir != 1) dir = 3;
        if (dead && (pad.Buttons & PSP_CTRL_START)) reset();

        if (!dead && ++frame >= 6) {
            frame = 0;
            int nx = sx[0] + (dir == 1) - (dir == 3);
            int ny = sy[0] + (dir == 2) - (dir == 0);
            if (nx < 0 || ny < 0 || nx >= W || ny >= H) dead = 1;
            for (int i = 0; i < len && !dead; i++)
                if (sx[i] == nx && sy[i] == ny) dead = 1;
            if (!dead) {
                int eat = (nx == fx && ny == fy);
                if (eat && len < W * H) len++;
                for (int i = len - 1; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; }
                sx[0] = nx; sy[0] = ny;
                if (eat) { score++; place_food(); }
            }
        }

        rect(0, 0, 480, 272, 0xFF101010);
        rect(fx * C + 1, OY + fy * C + 1, C - 2, C - 2, 0xFF0000FF);
        for (int i = 0; i < len; i++)
            rect(sx[i] * C + 1, OY + sy[i] * C + 1, C - 2, C - 2,
                 i == 0 ? 0xFF80FF80 : 0xFF00C000);

        pspDebugScreenSetXY(0, 0);
        if (dead) pspDebugScreenPrintf("Score: %d  GAME OVER - START = restart", score);
        else      pspDebugScreenPrintf("Score: %d", score);
    }
    return 0;
}
