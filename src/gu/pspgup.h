/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Packet encoders derived from PSPSDK's GU implementation.
 * Copyright (c) 2005 Jesper Svennevid
 */

#ifndef PSPGUP_H
#define PSPGUP_H

#include <pspgu.h>
#include <stdint.h>
#include <limits.h>

/** @defgroup GUP Graphics Utility packet construction
 * @{
 *
 * Build a display list in caller-owned memory without submitting it to the GE.
 * Each context has an independent cursor. Use GU constants and the same
 * argument ranges as the corresponding sceGu functions.
 *
 * Write back cached lists and referenced data before the GE reads them.
 * Keep both alive until execution finishes. Recording does not update GU's
 * software state or advance the stall address of a GU_DIRECT list.
 *
 * Example for a sublist called from an active GU_DIRECT list in GU_CALL_NORMAL
 * mode. Do not reuse the buffer until the GE has finished reading it.
 * @code
 * static unsigned int __attribute__((aligned(64))) list[64];
 * SceGupContext ctx;
 * sceGupStart(&ctx, list, sizeof(list));
 * sceGupTexWrap(&ctx, GU_REPEAT, GU_CLAMP);
 * sceGupPutRet(&ctx);
 * int bytes = sceGupEnd(&ctx);
 * if (bytes >= 0) {
 *     sceKernelDcacheWritebackRange(list, bytes);
 *     sceGuCallList(list);
 * }
 * @endcode
 */
typedef struct
{
	unsigned int *current;
	int used;
	int capacity;
} SceGupContext;

/** Begin recording into a 16-byte aligned buffer. Size is in bytes.
 * An invalid buffer or insufficient space makes sceGupEnd return -1.
 * Subsequent writes are ignored until the next sceGupStart.
 */
static inline void sceGupStart(SceGupContext *ctx, void *buffer, int size)
{
	ctx->current = (unsigned int *)buffer;
	ctx->capacity = size;
	ctx->used = (buffer && !((uintptr_t)buffer & 15) && size >= 0) ? 0 : -1;
}

/** Return the recorded byte count, or -1 on error. */
static inline int sceGupGetCurrentSize(const SceGupContext *ctx)
{
	return ctx->used;
}

/** Return the capacity supplied to sceGupStart, in bytes. */
static inline int sceGupGetMaxSize(const SceGupContext *ctx)
{
	return ctx->capacity;
}

/** Return the next write address. */
static inline void *sceGupGetCurrentAddr(const SceGupContext *ctx)
{
	return ctx->current;
}

/** Return the size in bytes without appending commands.
 * Use sceGupPutRet for a normal callable list or sceGupPutFinish for a
 * standalone list before ending it. Never submit a list if this returns -1.
 */
static inline int sceGupEnd(const SceGupContext *ctx)
{
	return sceGupGetCurrentSize(ctx);
}

/** @cond INTERNAL */
enum
{
	PSP_GUP_VADDR = 0x01,
	PSP_GUP_IADDR = 0x02,
	PSP_GUP_PRIM = 0x04,
	PSP_GUP_JUMP = 0x08,
	PSP_GUP_RET = 0x0b,
	PSP_GUP_END = 0x0c,
	PSP_GUP_FINISH = 0x0f,
	PSP_GUP_BASE = 0x10,
	PSP_GUP_VERTEX_TYPE = 0x12,
	PSP_GUP_TEX_SCALE_U = 0x48,
	PSP_GUP_TEX_SCALE_V = 0x49,
	PSP_GUP_TEX_OFFSET_U = 0x4a,
	PSP_GUP_TEX_OFFSET_V = 0x4b,
	PSP_GUP_SHADE_MODE = 0x50,
	PSP_GUP_TEX_FILTER = 0xc6,
	PSP_GUP_TEX_WRAP = 0xc7,
	PSP_GUP_ALPHA_TEST = 0xdb,
	PSP_GUP_Z_MASK = 0xe7,
	PSP_GUP_MASK_COLOR = 0xe8,
	PSP_GUP_MASK_ALPHA = 0xe9
};

static inline unsigned int pspGupCommand(unsigned int cmd, unsigned int arg)
{
	return (cmd << 24) | (arg & 0x00ffffffu);
}

static inline unsigned int pspGupFloat24(float value)
{
	unsigned int bits;
	__builtin_memcpy(&bits, &value, sizeof(bits));
	return bits >> 8;
}

// Reserve the entire packet before writing any of its words.
static inline int pspGupReserve(SceGupContext *ctx, int words)
{
	int bytes = words * 4;
	if (ctx->used < 0 || bytes > ctx->capacity - ctx->used)
	{
		ctx->used = -1;
		return 0;
	}
	ctx->used += bytes;
	return 1;
}

static inline void pspGupEmit(SceGupContext *ctx, unsigned int word)
{
	if (pspGupReserve(ctx, 1))
		*ctx->current++ = word;
}

static inline void pspGupEmitPair(SceGupContext *ctx, unsigned int first, unsigned int second)
{
	if (pspGupReserve(ctx, 2))
	{
		*ctx->current++ = first;
		*ctx->current++ = second;
	}
}

static inline void pspGupWriteJump(unsigned int *out, const void *next)
{
	uintptr_t target = (uintptr_t)next;
	out[0] = pspGupCommand(PSP_GUP_BASE, (target >> 8) & 0xf0000);
	out[1] = pspGupCommand(PSP_GUP_JUMP, target);
}
/** @endcond */

/** Allocate word-aligned data inside the list. A BASE/JUMP pair skips it.
 * Return NULL on failure and mark the list invalid until the next start.
 */
static inline void *sceGupGetMemory(SceGupContext *ctx, unsigned int size)
{
	// Allow for two command words and round the payload up to a word.
	if (size > INT_MAX - 11u)
	{
		ctx->used = -1;
		return NULL;
	}
	int words = 2 + (int)((size + 3u) / 4u);
	if (!pspGupReserve(ctx, words))
		return NULL;

	unsigned int *out = ctx->current;
	ctx->current += words;
	pspGupWriteJump(out, ctx->current);
	return out + 2;
}

/** Append a normal GU_CALL return. */
static inline void sceGupPutRet(SceGupContext *ctx)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_RET, 0));
}

/** Append FINISH and END for sceGuSendList. */
static inline void sceGupPutFinish(SceGupContext *ctx, unsigned short id)
{
	pspGupEmitPair(ctx, pspGupCommand(PSP_GUP_FINISH, id), pspGupCommand(PSP_GUP_END, 0));
}

static inline void sceGupTexWrap(SceGupContext *ctx, int u, int v)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_TEX_WRAP, u | ((unsigned int)v << 8)));
}

static inline void sceGupTexFilter(SceGupContext *ctx, int min_filter, int mag_filter)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_TEX_FILTER, min_filter | ((unsigned int)mag_filter << 8)));
}

static inline void sceGupDepthMask(SceGupContext *ctx, int mask)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_Z_MASK, mask));
}

static inline void sceGupShadeModel(SceGupContext *ctx, int mode)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_SHADE_MODE, mode));
}

static inline void sceGupAlphaFunc(SceGupContext *ctx, int func, int value, int mask)
{
	unsigned int arg = func | ((value & 0xff) << 8) | ((mask & 0xff) << 16);
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_ALPHA_TEST, arg));
}

static inline void sceGupPixelMask(SceGupContext *ctx, unsigned int mask)
{
	pspGupEmitPair(ctx, pspGupCommand(PSP_GUP_MASK_COLOR, mask),
	                pspGupCommand(PSP_GUP_MASK_ALPHA, mask >> 24));
}

static inline void sceGupTexScale(SceGupContext *ctx, float u, float v)
{
	pspGupEmitPair(ctx, pspGupCommand(PSP_GUP_TEX_SCALE_U, pspGupFloat24(u)),
	                pspGupCommand(PSP_GUP_TEX_SCALE_V, pspGupFloat24(v)));
}

static inline void sceGupTexOffset(SceGupContext *ctx, float u, float v)
{
	pspGupEmitPair(ctx, pspGupCommand(PSP_GUP_TEX_OFFSET_U, pspGupFloat24(u)),
	                pspGupCommand(PSP_GUP_TEX_OFFSET_V, pspGupFloat24(v)));
}

/** @cond INTERNAL */
static inline void pspGupWriteDrawArray(unsigned int **cursor, int prim, int vtype, int count,
                                        const void *indices, const void *vertices)
{
	if (vtype)
		*(*cursor)++ = pspGupCommand(PSP_GUP_VERTEX_TYPE, vtype);
	if (indices)
	{
		uintptr_t addr = (uintptr_t)indices;
		*(*cursor)++ = pspGupCommand(PSP_GUP_BASE, (addr >> 8) & 0xf0000);
		*(*cursor)++ = pspGupCommand(PSP_GUP_IADDR, addr);
	}
	if (vertices)
	{
		uintptr_t addr = (uintptr_t)vertices;
		*(*cursor)++ = pspGupCommand(PSP_GUP_BASE, (addr >> 8) & 0xf0000);
		*(*cursor)++ = pspGupCommand(PSP_GUP_VADDR, addr);
	}
	*(*cursor)++ = pspGupCommand(PSP_GUP_PRIM, ((unsigned int)prim << 16) | count);
}
/** @endcond */

/** Append a primitive. Zero vtype and NULL pointers reuse the current GE state. */
static inline void sceGupDrawArray(SceGupContext *ctx, int prim, int vtype, int count,
                                  const void *indices, const void *vertices)
{
	int words = 1 + (vtype != 0) + (indices ? 2 : 0) + (vertices ? 2 : 0);
	if (!pspGupReserve(ctx, words))
		return;

	pspGupWriteDrawArray(&ctx->current, prim, vtype, count, indices, vertices);
}

/** @} */
#endif
