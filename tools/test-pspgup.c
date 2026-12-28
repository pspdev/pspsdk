/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Host-side packet checks. No GE submission or PSP runtime required.
 */

#include <limits.h>
#include <stdio.h>
#include <pspgup.h>

#define CHECK(expr) do { \
	if (!(expr)) { \
		fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); \
		return 1; \
	} \
} while (0)

static unsigned int __attribute__((aligned(16))) a[128], b[16];

static int check_contexts(void)
{
	SceGupContext parent, child;
	sceGupStart(&parent, a, sizeof(a));
	sceGupTexProjMapMode(&parent, GU_NORMAL);
	sceGupBeginObject(&parent, 0, 8, NULL, NULL);
	CHECK(sceGupGetCurrentSize(&parent) == 16);
	CHECK(sceGupEnd(&parent) < 0);

	sceGupStart(&child, b, sizeof(b));
	sceGupBeginObject(&child, 0, 8, NULL, NULL);
	sceGupTexMapMode(&child, GU_TEXTURE_MATRIX, 0, 1);
	CHECK(sceGupEndObject(&child) == 0);
	CHECK(b[2] == (0x09000000u | ((uintptr_t)(b + 5) & 0xffffff)));
	CHECK(b[3] == 0xc0000001 && b[4] == 0xc1000100);
	CHECK(a[3] == 0x09000000);

	sceGupTexMapMode(&parent, GU_TEXTURE_MATRIX, 3, 2);
	CHECK(sceGupEndObject(&parent) == 0);
	CHECK(a[3] == (0x09000000u | ((uintptr_t)(a + 6) & 0xffffff)));
	CHECK(a[4] == 0xc0000301 && a[5] == 0xc1000203);
	sceGupPutRet(&parent);
	CHECK(sceGupEnd(&parent) == 28 && a[6] == 0x0b000000);

	sceGupStart(&parent, a, sizeof(a));
	sceGupTexMapMode(&parent, GU_TEXTURE_MATRIX, 0, 0);
	CHECK(a[0] == 0xc0000001);
	CHECK(sceGupEndObject(&parent) < 0);
	for (int i = 0; i < PSP_GUP_OBJECT_STACK_SIZE; ++i)
		sceGupBeginObject(&parent, 0, 8, NULL, NULL);
	void *end = sceGupGetCurrentAddr(&parent);
	sceGupBeginObject(&parent, 0, 8, NULL, NULL);
	CHECK(sceGupGetCurrentAddr(&parent) == end);
	CHECK(sceGupEndObject(&parent) < 0);
	for (int i = PSP_GUP_OBJECT_STACK_SIZE; i > 0; --i)
		CHECK(sceGupEndObject(&parent) == i - 1);
	return 0;
}

static int check_capacity(void)
{
	SceGupContext ctx;
	sceGupStart(&ctx, NULL, 16);
	CHECK(sceGupEnd(&ctx) < 0);
	sceGupStart(&ctx, a + 1, 16);
	CHECK(sceGupEnd(&ctx) < 0);
	sceGupStart(&ctx, a, -1);
	CHECK(sceGupEnd(&ctx) < 0);

	// Each primitive must fit in full, even with optional setup words.
	for (int i = 0; i < 8; ++i)
	{
		int size = 4 + ((i & 1) ? 4 : 0) + ((i & 2) ? 8 : 0) + ((i & 4) ? 8 : 0);
		for (int bytes = size - 1; bytes <= size; ++bytes)
		{
			a[0] = a[size / 4] = 0xdeadbeef;
			sceGupStart(&ctx, a, bytes);
			sceGupDrawArray(&ctx, GU_TRIANGLES, (i & 1) ? GU_VERTEX_32BITF : 0,
			                3, (i & 2) ? b : NULL, (i & 4) ? b : NULL);
			if (bytes < size)
			{
				sceGupPutRet(&ctx);
				CHECK(sceGupEnd(&ctx) < 0 && sceGupGetCurrentAddr(&ctx) == a);
				CHECK(a[0] == 0xdeadbeef);
			}
			else
			{
				CHECK(sceGupEnd(&ctx) == size && a[size / 4 - 1] == 0x04030003);
			}
			CHECK(a[size / 4] == 0xdeadbeef);
		}
	}

	sceGupStart(&ctx, a, 16);
	CHECK(sceGupGetMemory(&ctx, UINT_MAX) == NULL);
	CHECK(sceGupEnd(&ctx) < 0 && sceGupGetCurrentAddr(&ctx) == a);
	sceGupStart(&ctx, a, 16);
	CHECK(sceGupGetMemory(&ctx, 5) == a + 2 && sceGupEnd(&ctx) == 16);
	CHECK(a[1] == (0x08000000u | ((uintptr_t)(a + 4) & 0xffffff)));
	return 0;
}

static int check_state(void)
{
	SceGupContext ctx;
	sceGupStart(&ctx, a, sizeof(a));
	sceGupSetDrawSize(&ctx, 64, 32);
	sceGupScissor(&ctx, 2, 3, 10, 8);
	CHECK(sceGupGetCurrentSize(&ctx) == 0);
	sceGupEnable(&ctx, GU_SCISSOR_TEST);
	CHECK(a[0] == 0xd4000c02 && a[1] == 0xd500280b);
	CHECK(a[2] == 0x15000000 && a[3] == 0x1600280b);
	sceGupDisable(&ctx, GU_SCISSOR_TEST);
	CHECK(a[4] == 0xd4000000 && a[5] == 0xd5007c3f);
	CHECK(a[6] == 0x15000000 && a[7] == 0x16007c3f);
	sceGupEnable(&ctx, GU_FRAGMENT_2X);
	sceGupTexFunc(&ctx, GU_TFX_REPLACE, GU_TCC_RGBA);
	sceGupDisable(&ctx, GU_FRAGMENT_2X);
	CHECK(a[8] == 0xc9010000 && a[9] == 0xc9010103 && a[10] == 0xc9000103);

	static const unsigned char commands[] = {
		0x22, 0x23, 0xd4, 0x24, 0x21, 0x1d, 0x20, 0x1f, 0x1c, 0x1e, 0x17,
		0x18, 0x19, 0x1a, 0x1b, 0x25, 0x26, 0x27, 0x28, 0x51, 0x38, 0xc9
	};
	sceGupStart(&ctx, a, 100);
	sceGupSetAllStatus(&ctx, (1 << GU_MAX_STATUS) - 1);
	CHECK(sceGupEnd(&ctx) == 100);
	CHECK(sceGupGetAllStatus(&ctx) == (1 << GU_MAX_STATUS) - 1);
	for (int i = 0; i < GU_MAX_STATUS; ++i)
	{
		CHECK(sceGupGetStatus(&ctx, i));
		CHECK(a[i + (i > GU_SCISSOR_TEST ? 3 : 0)] >> 24 == commands[i]);
	}
	sceGupStart(&ctx, a, 99);
	sceGupSetAllStatus(&ctx, 0);
	CHECK(sceGupEnd(&ctx) < 0 && ctx.current == a && !sceGupGetAllStatus(&ctx));
	return 0;
}

static int check_packets(void)
{
	SceGupContext ctx;
	ScePspFMatrix4 matrix = {0};
	matrix.x.x = 1.0f;
	matrix.x.w = 2.0f;
	matrix.y.x = -1.0f;
	sceGupStart(&ctx, a, 52);
	sceGupSetMatrix(&ctx, GU_MODEL, &matrix);
	CHECK(sceGupEnd(&ctx) == 52 && a[0] == 0x3a000000);
	CHECK(a[1] == 0x3b3f8000 && a[4] == 0x3bbf8000);
	sceGupStart(&ctx, a, 68);
	sceGupSetMatrix(&ctx, GU_PROJECTION, &matrix);
	CHECK(sceGupEnd(&ctx) == 68 && a[4] == 0x3f400000 && a[5] == 0x3fbf8000);
	sceGupStart(&ctx, a, 67);
	sceGupSetMatrix(&ctx, GU_PROJECTION, &matrix);
	CHECK(sceGupEnd(&ctx) < 0 && ctx.current == a);

	sceGupStart(&ctx, a, 16);
	sceGupTexImage(&ctx, 2, 128, 64, 128, (void *)0x08123450);
	CHECK(a[0] == 0xa2123450 && a[1] == 0xaa080080);
	CHECK(a[2] == 0xba000607 && a[3] == 0xcb000000);
	CHECK(sceGupEnd(&ctx) == 16);
	sceGupStart(&ctx, a, 16);
	sceGupDrawArrayN(&ctx, GU_TRIANGLES, 0, 3, 4, NULL, NULL);
	CHECK(sceGupEnd(&ctx) == 16 && a[0] == 0x04030003 && a[3] == a[0]);
	sceGupStart(&ctx, a, 16);
	sceGupDrawArrayN(&ctx, GU_TRIANGLES, GU_VERTEX_32BITF, 3, INT_MAX, b, b);
	CHECK(sceGupEnd(&ctx) < 0 && ctx.current == a);
	sceGupStart(&ctx, a, 16);
	sceGupSignal(&ctx, GU_SIGNAL_PAUSE, 0x1234);
	CHECK(a[0] == 0x0e031234 && a[1] == 0x0c000000);
	CHECK(a[2] == 0x0f000000 && a[3] == 0x0c000000);
	return 0;
}

static int check_clear(void)
{
	SceGupContext ctx;
	// Two 32-pixel blocks, four vertices and eight command words.
	for (int bytes = 79; bytes <= 80; ++bytes)
	{
		sceGupStart(&ctx, a, bytes + 12);
		sceGupDrawBufferList(&ctx, GU_PSM_8888, NULL, 64);
		sceGupSetDrawSize(&ctx, 48, 16);
		sceGupClearColor(&ctx, 0xff123456);
		sceGupClearStencil(&ctx, 0x42);
		a[3] = a[23] = 0xdeadbeef;
		sceGupClear(&ctx, GU_COLOR_BUFFER_BIT | GU_FAST_CLEAR_BIT);
		CHECK(a[23] == 0xdeadbeef);
		if (bytes < 80)
		{
			CHECK(sceGupEnd(&ctx) < 0 && ctx.current == a + 3 && a[3] == 0xdeadbeef);
			continue;
		}
		CHECK(sceGupEnd(&ctx) == 92 && a[5] == 0x42123456);
		CHECK(a[6] == 0 && a[9] == 0x00100020 && a[15] == 0x00100040);
		CHECK(a[17] == 0xd3000101u);
		CHECK(a[21] == 0x04060004 && a[22] == 0xd3000000);
	}
	return 0;
}

static int check_cursor(void)
{
	SceGupContext ctx;
	sceGupResetContext(&ctx);
	CHECK(!sceGupGetStartAddr(&ctx) && !sceGupGetCurrentAddr(&ctx));
	CHECK(sceGupGetMaxSize(&ctx) == 0 && sceGupEnd(&ctx) == -1);

	// On the host, inspect the PSP alias without dereferencing it.
	void *cached = (void *)0x08804000;
	void *uncached = (void *)0x48804000;
	CHECK(pspGupListAlias(cached, GU_TRUE) == cached);
	CHECK(pspGupListAlias(uncached, GU_TRUE) == cached);
	CHECK(pspGupListAlias(cached, GU_FALSE) == uncached);
	CHECK(pspGupListAlias(uncached, GU_FALSE) == uncached);

	sceGupStartUncached(&ctx, NULL, 64);
	CHECK(sceGupEnd(&ctx) < 0);
	sceGupStartUncached(&ctx, cached, 64);
	CHECK(sceGupGetStartAddr(&ctx) == uncached);
	CHECK(sceGupGetCurrentAddr(&ctx) == sceGupGetStartAddr(&ctx));
	CHECK(sceGupEnd(&ctx) == 0);

	sceGupStart(&ctx, a, 16);
	sceGupEnable(&ctx, GU_BLEND);
	sceGupResetState(&ctx.state);
	CHECK(!sceGupGetAllStatus(&ctx) && sceGupEnd(&ctx) == 4);
	CHECK(sceGupSetCurrentAddr(&ctx, a) == 0);
	sceGupNop(&ctx);
	CHECK(a[0] == 0 && sceGupEnd(&ctx) == 4);
	CHECK(sceGupSetCurrentAddr(&ctx, a + 4) == 0 && sceGupEnd(&ctx) == 16);
	CHECK(sceGupSetCurrentAddr(&ctx, a + 5) < 0);
	CHECK(sceGupSetCurrentAddr(&ctx, a) < 0 && sceGupEnd(&ctx) < 0);
	sceGupStart(&ctx, a, 16);
	CHECK(sceGupSetCurrentAddr(&ctx, (char *)a + 1) < 0);
	sceGupStart(&ctx, a + 4, 16);
	CHECK(sceGupSetCurrentAddr(&ctx, a) < 0);

	sceGupStart(&ctx, a, 16);
	sceGupBeginObject(&ctx, 0, 8, NULL, NULL);
	CHECK(sceGupGetBoundingBoxNest(&ctx) == 1);
	CHECK(sceGupSetCurrentAddr(&ctx, a) < 0);
	sceGupResetBBox(&ctx.objects);
	CHECK(!sceGupGetBoundingBoxNest(&ctx) && sceGupEnd(&ctx) < 0);
	return 0;
}

static int check_alignment(void)
{
	SceGupContext ctx;
	for (unsigned int align = 4; align <= 128; align *= 2)
	{
		for (int i = 0; i < 16; ++i)
		{
			uintptr_t expected = ((uintptr_t)(a + i + 2) + align - 1) & ~(uintptr_t)(align - 1);
			int size = (int)(expected - (uintptr_t)a) + 8;
			a[i] = a[size / 4] = 0xdeadbeef;
			sceGupStart(&ctx, a, size - 1);
			CHECK(!sceGupSetCurrentAddr(&ctx, a + i));
			CHECK(!sceGupGetAlignedMemory(&ctx, align, 5));
			CHECK(sceGupEnd(&ctx) < 0 && a[i] == 0xdeadbeef);
			sceGupStart(&ctx, a, size);
			CHECK(!sceGupSetCurrentAddr(&ctx, a + i));
			CHECK((uintptr_t)sceGupGetAlignedMemory(&ctx, align, 5) == expected);
			CHECK(sceGupEnd(&ctx) == size && a[size / 4] == 0xdeadbeef);
			CHECK(a[i + 1] == (0x08000000 | ((uintptr_t)(a + size / 4) & 0xffffff)));
		}
	}
	const unsigned int invalid[] = {0, 1, 2, 3, 12, UINT_MAX};
	for (unsigned int i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
	{
		sceGupStart(&ctx, a, sizeof(a));
		CHECK(!sceGupGetAlignedMemory(&ctx, invalid[i], 4) && sceGupEnd(&ctx) < 0);
	}
	sceGupStart(&ctx, a, sizeof(a));
	CHECK(!sceGupGetAlignedMemory(&ctx, 64, UINT_MAX - 3) && sceGupEnd(&ctx) < 0);
	return 0;
}

static int check_palette_and_sprites(void)
{
	SceGupContext ctx;
	for (int i = 0; i < 8; ++i)
		b[i] = 0xff000000u + i;
	a[0] = a[15] = 0xdeadbeef;
	sceGupStart(&ctx, a, 59);
	sceGupClutCopyLoad(&ctx, 1, b);
	CHECK(sceGupEnd(&ctx) < 0 && a[0] == 0xdeadbeef);
	sceGupStart(&ctx, a, 60);
	sceGupClutCopyLoad(&ctx, 1, b);
	CHECK(sceGupEnd(&ctx) == 60 && a[15] == 0xdeadbeef);
	CHECK(a[12] == (0xb0000000 | ((uintptr_t)(a + 4) & 0xffffff)));
	CHECK(a[14] == 0xc4000001);
	for (int i = 0; i < 8; ++i)
		CHECK(a[4 + i] == b[i]);
	sceGupStart(&ctx, a, sizeof(a));
	sceGupClutCopyLoad(&ctx, INT_MAX, b);
	CHECK(sceGupEnd(&ctx) < 0);

	sceGupStart(&ctx, a, 44);
	sceGupDrawSprite(&ctx, 0, 0, 0, 0, 0, 0, 0);
	CHECK(sceGupEnd(&ctx) < 0);
	a[0] = a[11] = 0xdeadbeef;
	sceGupStart(&ctx, a, 43);
	sceGupSpriteMode(&ctx, 8, 16, 32, 64);
	sceGupDrawSprite(&ctx, 1, 2, 3, 4, 5, 0, 0);
	CHECK(sceGupEnd(&ctx) < 0 && a[0] == 0xdeadbeef);
	for (int rotate = 0; rotate < 4; ++rotate)
	{
		for (int flip = 0; flip < 4; ++flip)
		{
			sceGupStart(&ctx, a, 44);
			sceGupSpriteMode(&ctx, 8, 16, 32, 64);
			sceGupDrawSprite(&ctx, 1, 2, 3, 4, 5, flip, rotate);
			CHECK(sceGupEnd(&ctx) == 44 && a[11] == 0xdeadbeef);
			unsigned short v[10];
			__builtin_memcpy(v, a + 2, sizeof(v));
			CHECK(v[0] == ((flip & GU_FLIP_U) ? 12 : 4) && v[0] + v[5] == 16);
			CHECK(v[1] == ((flip & GU_FLIP_V) ? 21 : 5) && v[1] + v[6] == 26);
			CHECK(v[2] == (rotate >= 2 ? 33 : 1) && v[2] + v[7] == 34);
			CHECK(v[3] == ((rotate == 1 || rotate == 2) ? 66 : 2) && v[3] + v[8] == 68);
			CHECK(v[4] == 3 && v[9] == 3 && a[10] == 0x04060002);
		}
	}
	return 0;
}

static int check_more_commands(void)
{
	SceGupContext ctx;
	ScePspFVector3 pos = {1, -1, 2};
	sceGupStart(&ctx, a, sizeof(a));
	sceGupLight(&ctx, 1, GU_SPOTLIGHT, GU_POWERED_DIFFUSE, &pos);
	sceGupLightVector(&ctx, 1, &pos);
	sceGupLightType(&ctx, 1, GU_SPOTLIGHT, GU_POWERED_DIFFUSE);
	CHECK(a[0] == 0x663f8000 && a[1] == 0x67bf8000 && a[2] == 0x68400000 && a[3] == 0x60000202);
	for (int i = 0; i < 4; ++i)
		CHECK(a[i] == a[i + 4]);
	sceGupSignalJump(&ctx, (void *)0x08812340);
	CHECK(a[8] == 0x0e100881 && a[9] == 0x0c002340);
	sceGupTexLevelMode(&ctx, GU_TEXTURE_CONST, 8.0f);
	sceGupTexLevelMode(&ctx, GU_TEXTURE_CONST, -9.0f);
	CHECK(a[10] == 0xc87f0001 && a[11] == 0xc8800001);
	sceGupDrawBezier(&ctx, 0, 4, 7, NULL, NULL);
	sceGupDrawSpline(&ctx, 0, 4, 5, 1, 2, NULL, NULL);
	CHECK(a[12] == 0x05000704 && a[13] == 0x06090504);
	sceGupCopyImage(&ctx, GU_PSM_8888, 1, 2, 16, 8, 32, b, 3, 4, 64, a);
	CHECK(a[16] == 0xeb000801 && a[19] == 0xec001003);
	CHECK(a[20] == 0xee001c0f && a[21] == 0xea000001);
	CHECK(sceGupEnd(&ctx) == 88);
	return 0;
}

// Exercise each encoder with a full packet and with one byte missing.
// Both cases guard the next word. A short packet must not even start.
#define CHECK_PACKET(words, call) do { \
	a[0] = a[words] = 0xdeadbeef; \
	sceGupStart(&ctx, a, 4 * (words) - 1); \
	call; \
	CHECK(sceGupEnd(&ctx) < 0 && ctx.current == a); \
	CHECK(a[0] == 0xdeadbeef && a[words] == 0xdeadbeef); \
	sceGupStart(&ctx, a, 4 * (words)); \
	call; \
	CHECK(sceGupEnd(&ctx) == 4 * (words) && a[words] == 0xdeadbeef); \
} while (0)

static int check_encoder_sizes(void)
{
	SceGupContext ctx;
	ScePspFMatrix4 matrix = {0};
	ScePspIMatrix4 dither = {0};
	ScePspFVector3 direction = {1, 0, 0};

	CHECK_PACKET(1, sceGupSendCommandi(&ctx, 0x10, -1));
	CHECK(a[0] == 0x10ffffff);
	CHECK_PACKET(1, sceGupSendCommandf(&ctx, 0x42, 1.0f));
	CHECK(a[0] == 0x423f8000);
	CHECK_PACKET(2, sceGupPutFinish(&ctx, 0x1234));
	CHECK_PACKET(2, sceGupPutCall(&ctx, b));
	CHECK_PACKET(2, sceGupPutSignalCall(&ctx, (void *)0x08812340));
	CHECK(a[0] == 0x0e110881 && a[1] == 0x0c002340);
	CHECK_PACKET(2, sceGupPutSignalRet(&ctx));
	CHECK_PACKET(2, sceGupJump(&ctx, b));

	CHECK_PACKET(1, sceGupTexFlush(&ctx));
	CHECK_PACKET(3, sceGupTexMode(&ctx, GU_PSM_8888, 2, 0, 1));
	CHECK_PACKET(1, sceGupTexWrap(&ctx, GU_CLAMP, GU_REPEAT));
	CHECK_PACKET(1, sceGupTexFilter(&ctx, GU_LINEAR, GU_LINEAR));
	CHECK_PACKET(2, sceGupTexScale(&ctx, 0.5f, 1.0f));
	CHECK_PACKET(2, sceGupTexOffset(&ctx, 1.0f, 0.0f));
	CHECK_PACKET(1, sceGupTexSlope(&ctx, 1.0f));
	CHECK_PACKET(1, sceGupTexSync(&ctx));
	CHECK_PACKET(1, sceGupTexEnvColor(&ctx, 0x123456));
	CHECK_PACKET(3, sceGupClutLoad(&ctx, 1, b));
	CHECK_PACKET(1, sceGupClutMode(&ctx, GU_PSM_8888, 0, 255, 0));

	CHECK_PACKET(4, sceGupDepthRange(&ctx, 65535, 0));
	CHECK_PACKET(4, sceGupDepthOffset(&ctx, 32));
	CHECK_PACKET(1, sceGupDepthMask(&ctx, GU_TRUE));
	CHECK_PACKET(2, sceGupDepthBuffer(&ctx, NULL, 512));
	CHECK_PACKET(1, sceGupDepthFunc(&ctx, GU_LESS));
	CHECK_PACKET(1, sceGupShadeModel(&ctx, GU_SMOOTH));
	CHECK_PACKET(1, sceGupAlphaFunc(&ctx, GU_EQUAL, 128, 255));
	CHECK_PACKET(2, sceGupPixelMask(&ctx, 0x12345678));
	CHECK_PACKET(1, sceGupPatchDivide(&ctx, 8, 8));
	CHECK_PACKET(1, sceGupPatchFrontFace(&ctx, GU_CCW));
	CHECK_PACKET(1, sceGupPatchPrim(&ctx, GU_TRIANGLE_STRIP));
	CHECK_PACKET(4, sceGupViewport(&ctx, 2048, 2048, 480, 272));
	CHECK_PACKET(2, sceGupOffset(&ctx, 1808, 1912));
	CHECK_PACKET(1, sceGupFrontFace(&ctx, GU_CW));
	CHECK_PACKET(3, sceGupFog(&ctx, 1, 32, 0xffffff));
	CHECK_PACKET(1, sceGupStencilFunc(&ctx, GU_NOTEQUAL, 1, 255));
	CHECK_PACKET(1, sceGupStencilOp(&ctx, GU_KEEP, GU_INCR, GU_DECR));
	CHECK_PACKET(3, sceGupColorFunc(&ctx, GU_EQUAL, 0, 0xffffff));
	CHECK_PACKET(3, sceGupBlendFunc(&ctx, GU_ADD, GU_FIX, GU_FIX, 1, 2));
	CHECK_PACKET(1, sceGupLogicalOp(&ctx, GU_XOR));
	CHECK_PACKET(4, sceGupSetDither(&ctx, &dither));
	CHECK_PACKET(13, sceGupBoneMatrix(&ctx, 7, &matrix));
	CHECK_PACKET(1, sceGupMorphWeight(&ctx, 3, 0.5f));

	CHECK_PACKET(2, sceGupAmbient(&ctx, 0xffffffff));
	CHECK_PACKET(2, sceGupAmbientColor(&ctx, 0xffffffff));
	CHECK_PACKET(1, sceGupColorMaterial(&ctx, GU_AMBIENT));
	CHECK_PACKET(3, sceGupMaterial(&ctx, GU_AMBIENT_AND_DIFFUSE, 1));
	CHECK_PACKET(4, sceGupColor(&ctx, 0xffffffff));
	CHECK_PACKET(5, sceGupModelColor(&ctx, 0, 1, 2, 3));
	CHECK_PACKET(1, sceGupSpecular(&ctx, 2.0f));
	CHECK_PACKET(3, sceGupLightAtt(&ctx, 0, 1, 0, 0));
	CHECK_PACKET(2, sceGupLightColor(&ctx, 1, GU_DIFFUSE_AND_SPECULAR, 0x123456));
	CHECK_PACKET(5, sceGupLightSpot(&ctx, 2, &direction, 1, 0.5f));
	CHECK_PACKET(1, sceGupLightMode(&ctx, GU_SINGLE_COLOR));
	CHECK_PACKET(4, sceGupSetStatus(&ctx, GU_SCISSOR_TEST, 1));
	sceGupClearDepth(&ctx, 42);
	CHECK(ctx.state.clear_depth == 42 && sceGupEnd(&ctx) == 16);
	return 0;
}

int main(void)
{
	return check_contexts() || check_capacity() || check_state() || check_packets() || check_clear() ||
	       check_cursor() || check_alignment() || check_palette_and_sprites() ||
	       check_more_commands() || check_encoder_sizes();
}
