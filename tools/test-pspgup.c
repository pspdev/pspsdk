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

int main(void)
{
	return check_contexts() || check_capacity();
}
