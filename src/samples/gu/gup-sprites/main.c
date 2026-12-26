/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * A persistent star field and an animated fleet share an indexed atlas.
 */
#include "../common/gup-sample.h"
#include <math.h>

PSP_MODULE_INFO("GUP sprite fleet", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static unsigned int ALIGN64 sky[2048], fleet[256];
static SceGupContext background, foreground;

// Each digit indexes the palette. The atlas holds two engine frames and a star.
static const char ship[16][17] = {
	"0000000000000000",
	"0000000110000000",
	"0000001221000000",
	"0000001331000000",
	"0000013223100000",
	"0000013443100000",
	"0000134554310000",
	"0000134554310100",
	"0001333443331100",
	"0012233333322100",
	"0122236666322210",
	"0121161111611210",
	"0100017777100010",
	"0000007667000000",
	"0000000770000000",
	"0000000000000000"
};

static void makeAtlas(unsigned char *atlas)
{
	for (int y = 0; y < 16; ++y) {
		for (int x = 0; x < 16; ++x) {
			int pixel = ship[y][x] - '0';
			atlas[64 * y + x] = pixel;
			atlas[64 * y + x + 16] = y > 12 ? 0 : pixel;
			atlas[64 * y + x + 32] = (x == 7 || y == 7) ? 3 : 0;
			atlas[64 * y + x + 48] = 0;
		}
	}
}

static void bindAtlas(SceGupContext *ctx, const void *atlas)
{
	sceGupEnable(ctx, GU_TEXTURE_2D);
	sceGupEnable(ctx, GU_ALPHA_TEST);
	sceGupAlphaFunc(ctx, GU_GREATER, 0, 255);
	sceGupTexMode(ctx, GU_PSM_T8, 0, 0, 0);
	sceGupTexImage(ctx, 0, 64, 16, 64, atlas);
	sceGupTexFilter(ctx, GU_NEAREST, GU_NEAREST);
	sceGupTexFunc(ctx, GU_TFX_REPLACE, GU_TCC_RGBA);
	sceGupClutMode(ctx, GU_PSM_8888, 0, 255, 0);
}

static const void *recordSky(void)
{
	const unsigned int palette[8] = {
		0, 0xff956b50, 0xffe6aa45, 0xfffff8dd,
		0xffcc682c, 0xffefed52, 0xff517cff, 0xff82dcff
	};
	sceGupStart(&background, sky, sizeof(sky));
	unsigned char *atlas = sceGupGetAlignedMemory(&background, 64, 64 * 16);
	if (!atlas)
		return NULL;
	makeAtlas(atlas);
	bindAtlas(&background, atlas);
	// The palette is copied into the list, so this stack array can expire.
	sceGupClutCopyLoad(&background, 1, palette);
	unsigned int seed = 7;
	for (int i = 0; i < 96; ++i) {
		seed = seed * 1664525u + 1013904223u;
		int x = (seed >> 16) % 472, y = 42 + (seed & 255) % 180;
		int size = i % 8 ? 2 : 7, tile = i % 8 ? 1 : 7;
		sceGupSpriteMode(&background, tile, tile, size, size);
		sceGupDrawSprite(&background, x, y, 0, 39 - tile / 2, 7 - tile / 2, 0, 0);
	}
	sceGupPutRet(&background);
	int bytes = sceGupEnd(&background);
	if (bytes < 0)
		return NULL;
	sceKernelDcacheWritebackRange(sky, bytes);
	return atlas;
}

static int recordFleet(const void *atlas, int tick, int size, int flip, int turn)
{
	// finishFrame waited for the previous use of this uncached buffer.
	sceGupStartUncached(&foreground, fleet, sizeof(fleet));
	bindAtlas(&foreground, atlas);
	// The preceding sky list has loaded the star palette. Replace it for the fleet.
	const unsigned int palette[8] = {
		0, 0xff835033, 0xffe8a244, 0xfffff6e1,
		0xffcf5827, 0xffe5ee5e, 0xff356aff, 0xff65dfff
	};
	sceGupClutCopyLoad(&foreground, 1, palette);
	for (int i = 0; i < 8; ++i) {
		int x = (i * 61 + tick) % 520 - 40;
		int y = 70 + (i % 2) * 112 + 12 * sinf(tick * 0.04f + i);
		sceGupSpriteMode(&foreground, 16, 16, 32, 32);
		sceGupDrawSprite(&foreground, x, y, 0, ((tick / 6 + i) & 1) * 16,
		                 0, 0, GU_ROTATE_270);
	}
	sceGupSpriteMode(&foreground, 16, 16, size, size);
	sceGupDrawSprite(&foreground, 240 - size / 2, 136 - size / 2 + 6 * sinf(tick * 0.05f),
	                 0, (tick / 6 & 1) * 16, 0, flip, turn);
	sceGupPutRet(&foreground);
	return sceGupEnd(&foreground);
}

int main(void)
{
	if (initDisplay() < 0)
		return 1;
	const void *atlas = recordSky();
	if (!atlas)
		return quitSample(1);
	sceKernelDcacheWritebackInvalidateRange(fleet, sizeof(fleet));

	int tick = 0, size = 128, flip = 0, turn = 0, paused = 0;
	const char *flips[] = {"off", "U", "V", "UV"};
	while (running()) {
		unsigned int buttons = pressedButtons();
		if (buttons & PSP_CTRL_CROSS) paused ^= 1;
		if (buttons & PSP_CTRL_SQUARE) flip = (flip + 1) & 3;
		if (buttons & PSP_CTRL_LEFT) turn = (turn + 1) & 3;
		if (buttons & PSP_CTRL_RIGHT) turn = (turn + 3) & 3;
		if ((buttons & PSP_CTRL_UP) && size < 192) size += 16;
		if ((buttons & PSP_CTRL_DOWN) && size > 32) size -= 16;

		if (recordFleet(atlas, tick, size, flip, turn) < 0)
			return quitSample(2);
		if (sceGuStart(GU_DIRECT, direct) < 0)
			return quitSample(3);
		sceGuClear(GU_COLOR_BUFFER_BIT);
		int first = sceGuCallList(sceGupGetStartAddr(&background));
		int second = sceGuCallList(sceGupGetStartAddr(&foreground));
		if (finishFrame() < 0 || first < 0 || second < 0)
			return quitSample(4);

		textAt(2, 2, ACCENT);
		pspDebugScreenPrintf("02   SPRITE FLEET");
		textAt(34, 2, WHITE);
		pspDebugScreenPrintf("%3d px   %3d deg   Flip %s", size, turn * 90, flips[flip]);
		textAt(2, 31, MUTED);
		pspDebugScreenPrintf("Left/Right Rotate   Up/Down Scale   Square Flip   X %s",
		                     paused ? "Resume" : "Pause");
		presentFrame();
		if (!paused) ++tick;
	}
	return quitSample(0);
}
