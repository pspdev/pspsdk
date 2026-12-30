/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Display, input and text overlay shared by the GUP examples.
 */
#ifndef GUP_SAMPLE_H
#define GUP_SAMPLE_H

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgup.h>
#include "callbacks.h"

#define ALIGN64 __attribute__((aligned(64)))
#define BACKGROUND 0xff24170f
#define ACCENT     0xffcfef67
#define WHITE      0xfff9f6ec
#define MUTED      0xffc7aa91

static unsigned int ALIGN64 direct[1024];
static void *backBuffer;

static int initDisplay(void)
{
	setupCallbacks();
	pspDebugScreenInitEx(NULL, PSP_DISPLAY_PIXEL_FORMAT_8888, 0);
	pspDebugScreenEnableBackColor(0);
	if (sceGuInit() < 0 || sceGuStart(GU_DIRECT, direct) < 0)
		return -1;

	const int frame = 512 * 272 * 4;
	sceGuDrawBuffer(GU_PSM_8888, NULL, 512);
	sceGuDispBuffer(480, 272, (void *)frame, 512);
	sceGuDepthBuffer((void *)(2 * frame), 512);
	sceGuOffset(GU_SCR_OFFSETX, GU_SCR_OFFSETY);
	sceGuViewport(2048, 2048, 480, 272);
	sceGuScissor(0, 0, 480, 272);
	sceGuEnable(GU_SCISSOR_TEST);
	sceGuClearColor(BACKGROUND);
	sceGuClearDepth(0);
	if (sceGuFinish() < 0 || sceGuSync(GU_SYNC_FINISH, GU_SYNC_WAIT) < 0)
		return -1;
	sceDisplayWaitVblankStart();
	sceGuDisplay(GU_TRUE);
	return 0;
}

static unsigned int pressedButtons(void)
{
	static unsigned int previous;
	SceCtrlData pad;
	if (sceCtrlPeekBufferPositive(&pad, 1) <= 0)
		return 0;
	unsigned int pressed = pad.Buttons & ~previous;
	previous = pad.Buttons;
	return pressed;
}

static int finishFrame(void)
{
	// Wait before drawing text or reusing list and vertex storage.
	if (sceGuFinish() < 0 || sceGuSync(GU_SYNC_FINISH, GU_SYNC_WAIT) < 0)
		return -1;
	pspDebugScreenSetOffset((int)backBuffer);
	return 0;
}

static void textAt(int x, int y, unsigned int color)
{
	pspDebugScreenSetXY(x, y);
	pspDebugScreenSetTextColor(color);
}

static void presentFrame(void)
{
	sceDisplayWaitVblankStart();
	backBuffer = sceGuSwapBuffers();
}

static int quitSample(int error)
{
	if (error) {
		pspDebugScreenInit();
		pspDebugScreenPrintf("Failed to record or submit a list (error %d).", error);
		sceKernelDelayThread(3000000);
	}
	sceGuTerm();
	sceKernelExitGame();
	return error;
}

#endif
