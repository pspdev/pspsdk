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
	int scissor_enable;
	int scissor_start[2];
	int scissor_end[2];
	int near_plane;
	int far_plane;
	int depth_offset;
	int fragment_2x;
	int texture_function;
	int texture_proj_map_mode;
	int texture_map_mode;
	int draw_format;
	unsigned int clear_color;
	unsigned int clear_stencil;
	unsigned int clear_depth;
} SceGupState;

#define PSP_GUP_OBJECT_STACK_SIZE 32

typedef struct
{
	int depth;
	unsigned int *patch[PSP_GUP_OBJECT_STACK_SIZE];
} SceGupObjectStack;

typedef struct
{
	unsigned int *start;
	unsigned int *current;
	int capacity;
	SceGupState state;
	SceGupObjectStack objects;
} SceGupContext;

/** @cond INTERNAL */
static inline void pspGupResetState(SceGupState *state)
{
	state->scissor_enable = 0;
	state->scissor_start[0] = state->scissor_start[1] = 0;
	state->scissor_end[0] = state->scissor_end[1] = 0;
	state->near_plane = 0;
	state->far_plane = 1;
	state->depth_offset = 0;
	state->fragment_2x = 0;
	state->texture_function = 0;
	state->texture_proj_map_mode = 0;
	state->texture_map_mode = 0;
	state->draw_format = GU_PSM_5551;
	state->clear_color = 0;
	state->clear_stencil = 0;
	state->clear_depth = 0xffff;
}

// GU preserves rendering state between lists of the same mode.
static inline void pspGupStartList(SceGupContext *ctx, unsigned int *buffer)
{
	ctx->start = buffer;
	ctx->current = buffer;
	ctx->objects.depth = 0;
}

static inline int pspGupListSize(const SceGupContext *ctx)
{
	return (int)((uintptr_t)ctx->current - (uintptr_t)ctx->start);
}
/** @endcond */

/** Begin recording into a 16-byte aligned buffer. Size is in bytes.
 * An invalid buffer or insufficient space makes sceGupEnd return -1.
 * Subsequent writes are ignored until the next sceGupStart.
 */
static inline void sceGupStart(SceGupContext *ctx, void *buffer, int size)
{
	pspGupStartList(ctx, (unsigned int *)buffer);
	pspGupResetState(&ctx->state);
	ctx->capacity = size;
	if (((uintptr_t)buffer & 15) || size < 0)
		ctx->start = NULL;
}

/** Return the recorded byte count, or -1 on error. */
static inline int sceGupGetCurrentSize(const SceGupContext *ctx)
{
	return ctx->start ? pspGupListSize(ctx) : -1;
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
 * standalone list before ending it. Open conditional objects also cause an
 * error. Never submit a list if this returns -1.
 */
static inline int sceGupEnd(const SceGupContext *ctx)
{
	return ctx->objects.depth ? -1 : sceGupGetCurrentSize(ctx);
}

/** @cond INTERNAL */
enum
{
	PSP_GUP_VADDR = 0x01,
	PSP_GUP_IADDR = 0x02,
	PSP_GUP_PRIM = 0x04,
	PSP_GUP_BOUNDING_BOX = 0x07,
	PSP_GUP_JUMP = 0x08,
	PSP_GUP_BJUMP = 0x09,
	PSP_GUP_RET = 0x0b,
	PSP_GUP_END = 0x0c,
	PSP_GUP_FINISH = 0x0f,
	PSP_GUP_BASE = 0x10,
	PSP_GUP_VERTEX_TYPE = 0x12,
	PSP_GUP_VIEWPORT_Z_SCALE = 0x44,
	PSP_GUP_VIEWPORT_Z_CENTER = 0x47,
	PSP_GUP_TEX_SCALE_U = 0x48,
	PSP_GUP_TEX_SCALE_V = 0x49,
	PSP_GUP_TEX_OFFSET_U = 0x4a,
	PSP_GUP_TEX_OFFSET_V = 0x4b,
	PSP_GUP_SHADE_MODE = 0x50,
	PSP_GUP_TEX_MAP_MODE = 0xc0,
	PSP_GUP_TEX_SHADE_MAPPING = 0xc1,
	PSP_GUP_TEX_MODE = 0xc2,
	PSP_GUP_TEX_FORMAT = 0xc3,
	PSP_GUP_TEX_FILTER = 0xc6,
	PSP_GUP_TEX_WRAP = 0xc7,
	PSP_GUP_TEX_FUNC = 0xc9,
	PSP_GUP_TEX_FLUSH = 0xcb,
	PSP_GUP_MIN_Z = 0xd6,
	PSP_GUP_MAX_Z = 0xd7,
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
#ifdef PSPGUP_GU_INTERNAL
	(void)ctx;
	(void)words;
#else
	if (!ctx->start || words > (ctx->capacity - pspGupListSize(ctx)) / 4)
	{
		ctx->start = NULL;
		return 0;
	}
#endif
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
	// Rounding up must not wrap a large allocation into a small one.
	if (size > UINT_MAX - 3u)
	{
		ctx->start = NULL;
		return NULL;
	}
	int words = 2 + (size + 3u) / 4u;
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

/** Set the texture mapping mode and the U/V light indices (0 through 3). */
static inline void sceGupTexMapMode(SceGupContext *ctx, int mode, unsigned int lu, unsigned int lv)
{
	if (!pspGupReserve(ctx, 2))
		return;
	ctx->state.texture_map_mode = mode & 3;
	*ctx->current++ = pspGupCommand(PSP_GUP_TEX_MAP_MODE, ctx->state.texture_proj_map_mode | (mode & 3));
	*ctx->current++ = pspGupCommand(PSP_GUP_TEX_SHADE_MAPPING, ((lv & 3) << 8) | (lu & 3));
}

/** Change the projection source while retaining this context's texture map mode. */
static inline void sceGupTexProjMapMode(SceGupContext *ctx, int mode)
{
	if (!pspGupReserve(ctx, 1))
		return;
	ctx->state.texture_proj_map_mode = (mode & 3) << 8;
	*ctx->current++ = pspGupCommand(PSP_GUP_TEX_MAP_MODE,
	                               ctx->state.texture_proj_map_mode | ctx->state.texture_map_mode);
}

static inline void sceGupTexFunc(SceGupContext *ctx, int tfx, int tcc)
{
	if (!pspGupReserve(ctx, 1))
		return;
	ctx->state.texture_function = tfx | (tcc << 8);
	*ctx->current++ = pspGupCommand(PSP_GUP_TEX_FUNC, ctx->state.texture_function | ctx->state.fragment_2x);
}

static inline void sceGupTexFlush(SceGupContext *ctx)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_TEX_FLUSH, 0));
}

static inline void sceGupTexMode(SceGupContext *ctx, int tpsm, int maxmips, int mc, int swizzle)
{
	if (!pspGupReserve(ctx, 3))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_TEX_MODE, (maxmips << 16) | (mc << 8) | swizzle);
	*ctx->current++ = pspGupCommand(PSP_GUP_TEX_FORMAT, tpsm);
	*ctx->current++ = pspGupCommand(PSP_GUP_TEX_FLUSH, 0);
}

static inline void sceGupTexWrap(SceGupContext *ctx, int u, int v)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_TEX_WRAP, u | ((unsigned int)v << 8)));
}

static inline void sceGupTexFilter(SceGupContext *ctx, int min_filter, int mag_filter)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_TEX_FILTER, min_filter | ((unsigned int)mag_filter << 8)));
}

/** @cond INTERNAL */
static inline void pspGupWriteDepthRange(SceGupContext *ctx, int znear, int zfar)
{
	float z = ((float)znear + (float)zfar) * 0.5f;
	ctx->state.near_plane = znear;
	ctx->state.far_plane = zfar;
	*ctx->current++ = pspGupCommand(PSP_GUP_VIEWPORT_Z_SCALE, pspGupFloat24(z - znear));
	*ctx->current++ = pspGupCommand(PSP_GUP_VIEWPORT_Z_CENTER, pspGupFloat24(z + ctx->state.depth_offset));
	*ctx->current++ = pspGupCommand(PSP_GUP_MIN_Z, znear < zfar ? znear : zfar);
	*ctx->current++ = pspGupCommand(PSP_GUP_MAX_Z, znear > zfar ? znear : zfar);
}

/** @endcond */

static inline void sceGupDepthRange(SceGupContext *ctx, int znear, int zfar)
{
	if (pspGupReserve(ctx, 4))
		pspGupWriteDepthRange(ctx, znear, zfar);
}

static inline void sceGupDepthOffset(SceGupContext *ctx, unsigned int offset)
{
	if (!pspGupReserve(ctx, 4))
		return;
	ctx->state.depth_offset = offset;
	pspGupWriteDepthRange(ctx, ctx->state.near_plane, ctx->state.far_plane);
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

static inline void sceGupClearColor(SceGupContext *ctx, unsigned int color)
{
	ctx->state.clear_color = color;
}

static inline void sceGupClearDepth(SceGupContext *ctx, unsigned int depth)
{
	ctx->state.clear_depth = depth;
}

static inline void sceGupClearStencil(SceGupContext *ctx, unsigned int stencil)
{
	ctx->state.clear_stencil = stencil;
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
static inline int pspGupVertexWords(int vtype, const void *indices, const void *vertices)
{
	return (vtype != 0) + (indices ? 2 : 0) + (vertices ? 2 : 0);
}

static inline void pspGupVertexData(SceGupContext *ctx, int vtype,
                                    const void *indices, const void *vertices)
{
	if (vtype)
		*ctx->current++ = pspGupCommand(PSP_GUP_VERTEX_TYPE, vtype);
	if (indices)
	{
		uintptr_t addr = (uintptr_t)indices;
		*ctx->current++ = pspGupCommand(PSP_GUP_BASE, (addr >> 8) & 0xf0000);
		*ctx->current++ = pspGupCommand(PSP_GUP_IADDR, addr);
	}
	if (vertices)
	{
		uintptr_t addr = (uintptr_t)vertices;
		*ctx->current++ = pspGupCommand(PSP_GUP_BASE, (addr >> 8) & 0xf0000);
		*ctx->current++ = pspGupCommand(PSP_GUP_VADDR, addr);
	}
}
/** @endcond */

/** Append a primitive. Zero vtype and NULL pointers reuse the current GE state. */
static inline void sceGupDrawArray(SceGupContext *ctx, int prim, int vtype, int count,
                                  const void *indices, const void *vertices)
{
	if (!pspGupReserve(ctx, 1 + pspGupVertexWords(vtype, indices, vertices)))
		return;
	pspGupVertexData(ctx, vtype, indices, vertices);
	*ctx->current++ = pspGupCommand(PSP_GUP_PRIM, ((unsigned int)prim << 16) | count);
}

/** Record a bounding box and reserve the conditional jump patched by sceGupEndObject. */
static inline void sceGupBeginObject(SceGupContext *ctx, int vtype, int count,
                                    const void *indices, const void *vertices)
{
	SceGupObjectStack *objects = &ctx->objects;
	if (objects->depth >= PSP_GUP_OBJECT_STACK_SIZE)
	{
		// Balance excess begins without consuming a parent's patch.
		objects->depth++;
		return;
	}
	if (!pspGupReserve(ctx, 3 + pspGupVertexWords(vtype, indices, vertices)))
		return;
	pspGupVertexData(ctx, vtype, indices, vertices);
	*ctx->current++ = pspGupCommand(PSP_GUP_BOUNDING_BOX, count);
	objects->patch[objects->depth++] = ctx->current;
	*ctx->current++ = pspGupCommand(PSP_GUP_BASE, 0);
	*ctx->current++ = pspGupCommand(PSP_GUP_BJUMP, 0);
}

/** Patch the matching jump and return the remaining depth, or a negative error. */
static inline int sceGupEndObject(SceGupContext *ctx)
{
	SceGupObjectStack *objects = &ctx->objects;
	if (!ctx->start)
		return -1;
	if (objects->depth <= 0)
		return (int)0x80000025; // No matching begin.
	if (--objects->depth >= PSP_GUP_OBJECT_STACK_SIZE)
		return -1;

	unsigned int *patch = objects->patch[objects->depth];
	uintptr_t target = (uintptr_t)ctx->current;
	patch[0] = pspGupCommand(PSP_GUP_BASE, (target >> 8) & 0xf0000);
	patch[1] = pspGupCommand(PSP_GUP_BJUMP, target);
	return objects->depth;
}

/** @} */
#endif
