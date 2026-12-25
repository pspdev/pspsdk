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

int main(void)
{
	return check_contexts() || check_capacity() || check_state() || check_packets() || check_clear();
}
