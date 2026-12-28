/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Record the same textured cube twice. Only the transform changes per frame.
 */
#include "../common/gup-sample.h"
#include <pspgum.h>
#include <stdlib.h>

PSP_MODULE_INFO("GUP reusable cube", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

typedef struct {
	float u, v;
	unsigned int color;
	float x, y, z;
} Vertex;

static Vertex ALIGN64 faces[6][4];
static unsigned int ALIGN64 texture[64][64];
static unsigned int ALIGN64 packets[2][64];

static void makeCube(void)
{
	static const unsigned int colors[] = {
		0xffefcf47, 0xff687aff, 0xff99e65e, 0xffed86bd, 0xff5abfff, 0xfffa9871
	};
	static const int corners[6][4] = {
		{4,5,7,6}, {1,0,2,3}, {6,7,3,2}, {0,1,5,4}, {0,4,6,2}, {5,1,3,7}
	};
	for (int f = 0; f < 6; ++f) {
		for (int i = 0; i < 4; ++i) {
			int n = corners[f][i];
			faces[f][i] = (Vertex){
				i == 1 || i == 2, i < 2, colors[f],
				n & 1 ? 1 : -1, n & 2 ? 1 : -1, n & 4 ? 1 : -1
			};
		}
	}

	// A framed checker texture with a diamond at the center.
	for (int y = 0; y < 64; ++y) {
		for (int x = 0; x < 64; ++x) {
			int d = abs(x - 32) + abs(y - 32);
			int edge = x < 3 || y < 3 || x >= 61 || y >= 61;
			texture[y][x] = edge || (d > 7 && d < 16) ? 0xff303030 :
			                 ((x ^ y) & 8) ? 0xffffffff : 0xffd0d0d0;
		}
	}
	// The GE reads these independently of the list's cache policy.
	sceKernelDcacheWritebackRange(faces, sizeof(faces));
	sceKernelDcacheWritebackRange(texture, sizeof(texture));
}

static int recordCube(int uncached)
{
	SceGupContext ctx;
	void *buffer = packets[uncached];
	int capacity = sizeof(packets[0]);
	if (uncached) {
		// Transfer ownership of these cache lines before switching aliases.
		sceKernelDcacheWritebackInvalidateRange(buffer, capacity);
		sceGupStartUncached(&ctx, buffer, capacity);
	} else {
		sceGupStart(&ctx, buffer, capacity);
	}

	sceGupTexMode(&ctx, GU_PSM_8888, 0, 0, 0);
	sceGupTexImage(&ctx, 0, 64, 64, 64, texture);
	sceGupTexFunc(&ctx, GU_TFX_MODULATE, GU_TCC_RGB);
	sceGupTexFilter(&ctx, GU_LINEAR, GU_LINEAR);
	sceGupTexWrap(&ctx, GU_CLAMP, GU_CLAMP);
	sceGupTexScale(&ctx, 1, 1);
	for (int i = 0; i < 6; ++i)
		sceGupDrawArray(&ctx, GU_TRIANGLE_FAN, GU_TEXTURE_32BITF | GU_COLOR_8888 |
		                GU_VERTEX_32BITF, 4, NULL, faces[i]);

	// End checks capacity and returns a byte count. PutRet makes this callable.
	sceGupPutRet(&ctx);
	int bytes = sceGupEnd(&ctx);
	if (bytes >= 0 && !uncached)
		sceKernelDcacheWritebackRange(buffer, bytes);
	return bytes;
}

int main(void)
{
	if (initDisplay() < 0)
		return 1;
	makeCube();
	int sizes[2] = {recordCube(0), recordCube(1)};
	if (sizes[0] < 0 || sizes[1] < 0)
		return quitSample(1);

	int mode = 0, paused = 0;
	float angle = 0.6f;
	while (running()) {
		unsigned int buttons = pressedButtons();
		if (buttons & PSP_CTRL_TRIANGLE) mode ^= 1;
		if (buttons & PSP_CTRL_CROSS) paused ^= 1;

		if (sceGuStart(GU_DIRECT, direct) < 0)
			return quitSample(2);
		sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
		sceGuDepthRange(65535, 0);
		sceGuDepthFunc(GU_GEQUAL);
		sceGuEnable(GU_DEPTH_TEST);
		sceGuEnable(GU_TEXTURE_2D);
		sceGuEnable(GU_CLIP_PLANES);
		sceGumMatrixMode(GU_PROJECTION);
		sceGumLoadIdentity();
		sceGumPerspective(55, GU_SCR_ASPECT, 0.5f, 20);
		sceGumMatrixMode(GU_VIEW);
		sceGumLoadIdentity();
		sceGumMatrixMode(GU_MODEL);
		sceGumLoadIdentity();
		ScePspFVector3 position = {0, 0, -4.7f};
		ScePspFVector3 rotation = {angle * 0.7f, angle, angle * 0.3f};
		sceGumTranslate(&position);
		sceGumRotateXYZ(&rotation);
		sceGumUpdateMatrix();

		// Both aliases address the same physical RAM for the GE.
		int result = sceGuCallList(packets[mode]);
		if (finishFrame() < 0 || result < 0)
			return quitSample(3);

		textAt(2, 2, ACCENT);
		pspDebugScreenPrintf("01   REUSABLE CUBE");
		textAt(44, 2, WHITE);
		pspDebugScreenPrintf("%s   %d bytes", mode ? "UNCACHED" : "CACHED", sizes[mode]);
		textAt(2, 31, MUTED);
		pspDebugScreenPrintf("Triangle  Switch list       X  %s", paused ? "Resume" : "Pause");
		presentFrame();
		if (!paused) angle += 0.015f;
	}
	return quitSample(0);
}
