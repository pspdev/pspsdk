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
 * argument ranges as the corresponding sceGu functions. Pass the context
 * first. Each sceGupStart resets its state, including the draw size (480 x
 * 272), pixel format (GU_PSM_5551) and status bits (all disabled). It emits
 * no reset commands. Set any state a list depends on explicitly.
 *
 * Use sceGupDrawBufferList and sceGupDepthBuffer for render targets. GU
 * retains display setup, buffer swapping, callbacks, submission and sync.
 * Use sceGupPutCall for normal calls and sceGupPutSignalCall for signal
 * calls. The return command in the called list must match the call type.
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
	int status;
	int width, height;
	int scissor_enable;
	unsigned int scissor_start, scissor_end;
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
	state->status = 0;
	state->width = GU_SCR_WIDTH;
	state->height = GU_SCR_HEIGHT;
	state->scissor_enable = 0;
	state->scissor_start = state->scissor_end = 0;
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
	PSP_GUP_BEZIER = 0x5,
	PSP_GUP_SPLINE = 0x6,
	PSP_GUP_BOUNDING_BOX = 0x07,
	PSP_GUP_JUMP = 0x08,
	PSP_GUP_BJUMP = 0x09,
	PSP_GUP_CALL = 0xa,
	PSP_GUP_RET = 0x0b,
	PSP_GUP_END = 0x0c,
	PSP_GUP_SIGNAL = 0xe,
	PSP_GUP_FINISH = 0x0f,
	PSP_GUP_BASE = 0x10,
	PSP_GUP_VERTEX_TYPE = 0x12,
	PSP_GUP_REGION1 = 0x15,
	PSP_GUP_REGION2 = 0x16,
	PSP_GUP_LIGHTING_ENABLE = 0x17,
	PSP_GUP_LIGHT_ENABLE0 = 0x18,
	PSP_GUP_LIGHT_ENABLE1 = 0x19,
	PSP_GUP_LIGHT_ENABLE2 = 0x1a,
	PSP_GUP_LIGHT_ENABLE3 = 0x1b,
	PSP_GUP_DEPTH_CLIP_ENABLE = 0x1c,
	PSP_GUP_CULL_FACE_ENABLE = 0x1d,
	PSP_GUP_TEXTURE_ENABLE = 0x1e,
	PSP_GUP_FOG_ENABLE = 0x1f,
	PSP_GUP_DITHER_ENABLE = 0x20,
	PSP_GUP_ALPHA_BLEND_ENABLE = 0x21,
	PSP_GUP_ALPHA_TEST_ENABLE = 0x22,
	PSP_GUP_Z_TEST_ENABLE = 0x23,
	PSP_GUP_STENCIL_TEST_ENABLE = 0x24,
	PSP_GUP_ANTI_ALIAS_ENABLE = 0x25,
	PSP_GUP_PATCH_CULL_ENABLE = 0x26,
	PSP_GUP_COLOR_TEST_ENABLE = 0x27,
	PSP_GUP_LOGIC_OP_ENABLE = 0x28,
	PSP_GUP_BONE_MATRIX_NUMBER = 0x2a,
	PSP_GUP_BONE_MATRIX_DATA = 0x2b,
	PSP_GUP_MORPH_WEIGHT0 = 0x2c,
	PSP_GUP_PATCH_DIVISION = 0x36,
	PSP_GUP_PATCH_PRIMITIVE = 0x37,
	PSP_GUP_PATCH_FACING = 0x38,
	PSP_GUP_WORLD_MATRIX_NUMBER = 0x3a,
	PSP_GUP_WORLD_MATRIX_DATA = 0x3b,
	PSP_GUP_VIEW_MATRIX_NUMBER = 0x3c,
	PSP_GUP_VIEW_MATRIX_DATA = 0x3d,
	PSP_GUP_PROJ_MATRIX_NUMBER = 0x3e,
	PSP_GUP_PROJ_MATRIX_DATA = 0x3f,
	PSP_GUP_TGEN_MATRIX_NUMBER = 0x40,
	PSP_GUP_TGEN_MATRIX_DATA = 0x41,
	PSP_GUP_VIEWPORT_X_SCALE = 0x42,
	PSP_GUP_VIEWPORT_Y_SCALE = 0x43,
	PSP_GUP_VIEWPORT_Z_SCALE = 0x44,
	PSP_GUP_VIEWPORT_X_CENTER = 0x45,
	PSP_GUP_VIEWPORT_Y_CENTER = 0x46,
	PSP_GUP_VIEWPORT_Z_CENTER = 0x47,
	PSP_GUP_TEX_SCALE_U = 0x48,
	PSP_GUP_TEX_SCALE_V = 0x49,
	PSP_GUP_TEX_OFFSET_U = 0x4a,
	PSP_GUP_TEX_OFFSET_V = 0x4b,
	PSP_GUP_OFFSET_X = 0x4c,
	PSP_GUP_OFFSET_Y = 0x4d,
	PSP_GUP_SHADE_MODE = 0x50,
	PSP_GUP_NORMAL_REVERSE = 0x51,
	PSP_GUP_MATERIAL_COLOR = 0x53,
	PSP_GUP_MATERIAL_EMISSIVE = 0x54,
	PSP_GUP_AMBIENT_COLOR = 0x55,
	PSP_GUP_MATERIAL_DIFFUSE = 0x56,
	PSP_GUP_MATERIAL_SPECULAR = 0x57,
	PSP_GUP_AMBIENT_ALPHA = 0x58,
	PSP_GUP_MATERIAL_SPECULAR_COEF = 0x5b,
	PSP_GUP_AMBIENT_LIGHT_COLOR = 0x5c,
	PSP_GUP_AMBIENT_LIGHT_ALPHA = 0x5d,
	PSP_GUP_LIGHT_MODE = 0x5e,
	PSP_GUP_LIGHT_TYPE0 = 0x5f,
	PSP_GUP_LIGHT0_X = 0x63,
	PSP_GUP_LIGHT0_Y = 0x64,
	PSP_GUP_LIGHT0_Z = 0x65,
	PSP_GUP_LIGHT0_DIRECTION_X = 0x6f,
	PSP_GUP_LIGHT0_DIRECTION_Y = 0x70,
	PSP_GUP_LIGHT0_DIRECTION_Z = 0x71,
	PSP_GUP_LIGHT0_CONSTANT_ATTEN = 0x7b,
	PSP_GUP_LIGHT0_LINEAR_ATTEN = 0x7c,
	PSP_GUP_LIGHT0_QUADRATIC_ATTEN = 0x7d,
	PSP_GUP_LIGHT0_EXPONENT_ATTEN = 0x87,
	PSP_GUP_LIGHT0_CUTOFF_ATTEN = 0x8b,
	PSP_GUP_LIGHT0_AMBIENT = 0x8f,
	PSP_GUP_LIGHT0_DIFFUSE = 0x90,
	PSP_GUP_LIGHT0_SPECULAR = 0x91,
	PSP_GUP_CULL = 0x9b,
	PSP_GUP_FRAME_BUF_PTR = 0x9c,
	PSP_GUP_FRAME_BUF_WIDTH = 0x9d,
	PSP_GUP_Z_BUF_PTR = 0x9e,
	PSP_GUP_Z_BUF_WIDTH = 0x9f,
	PSP_GUP_TEX_ADDR0 = 0xa0,
	PSP_GUP_TEX_BUF_WIDTH0 = 0xa8,
	PSP_GUP_CLUT_BUF_PTR = 0xb0,
	PSP_GUP_CLUT_BUF_WIDTH = 0xb1,
	PSP_GUP_TRANSFER_SRC = 0xb2,
	PSP_GUP_TRANSFER_SRC_W = 0xb3,
	PSP_GUP_TRANSFER_DST = 0xb4,
	PSP_GUP_TRANSFER_DST_W = 0xb5,
	PSP_GUP_TEX_SIZE0 = 0xb8,
	PSP_GUP_TEX_MAP_MODE = 0xc0,
	PSP_GUP_TEX_SHADE_MAPPING = 0xc1,
	PSP_GUP_TEX_MODE = 0xc2,
	PSP_GUP_TEX_FORMAT = 0xc3,
	PSP_GUP_CLUT_LOAD = 0xc4,
	PSP_GUP_CLUT_FORMAT = 0xc5,
	PSP_GUP_TEX_FILTER = 0xc6,
	PSP_GUP_TEX_WRAP = 0xc7,
	PSP_GUP_TEX_LEVEL = 0xc8,
	PSP_GUP_TEX_FUNC = 0xc9,
	PSP_GUP_TEX_ENV_COLOR = 0xca,
	PSP_GUP_TEX_FLUSH = 0xcb,
	PSP_GUP_TEX_SYNC = 0xcc,
	PSP_GUP_FOG1 = 0xcd,
	PSP_GUP_FOG2 = 0xce,
	PSP_GUP_FOG_COLOR = 0xcf,
	PSP_GUP_TEX_LOD_SLOPE = 0xd0,
	PSP_GUP_FRAMEBUF_PIX_FORMAT = 0xd2,
	PSP_GUP_CLEAR_MODE = 0xd3,
	PSP_GUP_SCISSOR1 = 0xd4,
	PSP_GUP_SCISSOR2 = 0xd5,
	PSP_GUP_MIN_Z = 0xd6,
	PSP_GUP_MAX_Z = 0xd7,
	PSP_GUP_COLOR_TEST = 0xd8,
	PSP_GUP_COLOR_REF = 0xd9,
	PSP_GUP_COLOR_TESTMASK = 0xda,
	PSP_GUP_ALPHA_TEST = 0xdb,
	PSP_GUP_STENCIL_TEST = 0xdc,
	PSP_GUP_STENCIL_OP = 0xdd,
	PSP_GUP_Z_TEST = 0xde,
	PSP_GUP_BLEND_MODE = 0xdf,
	PSP_GUP_BLEND_FIXED_A = 0xe0,
	PSP_GUP_BLEND_FIXED_B = 0xe1,
	PSP_GUP_DITH0 = 0xe2,
	PSP_GUP_DITH1 = 0xe3,
	PSP_GUP_DITH2 = 0xe4,
	PSP_GUP_DITH3 = 0xe5,
	PSP_GUP_LOGIC_OP = 0xe6,
	PSP_GUP_Z_MASK = 0xe7,
	PSP_GUP_MASK_COLOR = 0xe8,
	PSP_GUP_MASK_ALPHA = 0xe9,
	PSP_GUP_TRANSFER_START = 0xea,
	PSP_GUP_TRANSFER_SRC_OFFSET = 0xeb,
	PSP_GUP_TRANSFER_DST_OFFSET = 0xec,
	PSP_GUP_TRANSFER_SIZE = 0xee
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
	int depth = objects->depth;
	if (depth >= PSP_GUP_OBJECT_STACK_SIZE)
	{
		// Balance excess begins without consuming a parent's patch.
		objects->depth++;
		return;
	}
	if (!pspGupReserve(ctx, 3 + pspGupVertexWords(vtype, indices, vertices)))
		return;
	pspGupVertexData(ctx, vtype, indices, vertices);
	*ctx->current++ = pspGupCommand(PSP_GUP_BOUNDING_BOX, count);
	objects->patch[depth] = ctx->current;
	objects->depth = depth + 1;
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
	int depth = --objects->depth;
	if (depth >= PSP_GUP_OBJECT_STACK_SIZE)
		return -1;

	unsigned int *patch = objects->patch[depth];
	uintptr_t target = (uintptr_t)ctx->current;
	patch[0] = pspGupCommand(PSP_GUP_BASE, (target >> 8) & 0xf0000);
	patch[1] = pspGupCommand(PSP_GUP_BJUMP, target);
	return depth;
}

/** Emit a raw command with the low 24 bits of argument. Does not update tracked state. */
static inline void sceGupSendCommandi(SceGupContext *ctx, int cmd, int argument)
{
	pspGupEmit(ctx, pspGupCommand(cmd, argument));
}

/** Emit a raw command with the upper 24 bits of a float. */
static inline void sceGupSendCommandf(SceGupContext *ctx, int cmd, float argument)
{
	pspGupEmit(ctx, pspGupCommand(cmd, pspGupFloat24(argument)));
}

static inline void sceGupSignal(SceGupContext *ctx, int mode, int id)
{
	if (!pspGupReserve(ctx, mode == GU_SIGNAL_PAUSE ? 4 : 2))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_SIGNAL, ((mode & 0xff) << 16) | (id & 0xffff));
	*ctx->current++ = pspGupCommand(PSP_GUP_END, 0);

	if (mode == GU_SIGNAL_PAUSE)
	{
		*ctx->current++ = pspGupCommand(PSP_GUP_FINISH, 0);
		*ctx->current++ = pspGupCommand(PSP_GUP_END, 0);
	}
}

/** Call a sublist ending in sceGupPutRet. */
static inline void sceGupPutCall(SceGupContext *ctx, const void *list)
{
	uintptr_t addr = (uintptr_t)list;
	pspGupEmitPair(ctx, pspGupCommand(PSP_GUP_BASE, (addr >> 8) & 0xf0000), pspGupCommand(PSP_GUP_CALL, addr));
}

/** Call a sublist ending in sceGupPutSignalRet. Requires GU signal handling. */
static inline void sceGupPutSignalCall(SceGupContext *ctx, const void *list)
{
	unsigned int addr = (uintptr_t)list;
	pspGupEmitPair(ctx, pspGupCommand(PSP_GUP_SIGNAL, (0x11 << 16) | (addr >> 16)), pspGupCommand(PSP_GUP_END, addr & 0xffff));
}

static inline void sceGupPutSignalRet(SceGupContext *ctx)
{
	pspGupEmitPair(ctx, pspGupCommand(PSP_GUP_SIGNAL, 0x12 << 16), pspGupCommand(PSP_GUP_END, 0));
}

static inline void sceGupJump(SceGupContext *ctx, const void *list)
{
	if (pspGupReserve(ctx, 2))
	{
		pspGupWriteJump(ctx->current, list);
		ctx->current += 2;
	}
}

static inline void sceGupNop(SceGupContext *ctx)
{
	pspGupEmit(ctx, 0);
}

static inline void sceGupTexImage(SceGupContext *ctx, int mipmap, int width, int height, int tbw, const void *tbp)
{
	if (!pspGupReserve(ctx, 4))
		return;
	unsigned int texAddr = (PSP_GUP_TEX_ADDR0 + mipmap);
	unsigned int texBufWidth = (PSP_GUP_TEX_BUF_WIDTH0 + mipmap);
	unsigned int texSize = (PSP_GUP_TEX_SIZE0 + mipmap);
	*ctx->current++ = pspGupCommand(texAddr, (uintptr_t)tbp);
	*ctx->current++ = pspGupCommand(texBufWidth, ((((uintptr_t)tbp) >> 8) & 0x0f0000) | tbw);
	*ctx->current++ = pspGupCommand(texSize, ((31 - __builtin_clz(height)) << 8) | (31 - __builtin_clz(width)));
	*ctx->current++ = pspGupCommand(PSP_GUP_TEX_FLUSH, 0);
}

static inline void sceGupTexLevelMode(SceGupContext *ctx, unsigned int mode, float bias)
{
	// Clamp to the signed 4.4 range before converting to an integer.
	int offset;
	if (bias >= 7.9375f)
		offset = 127;
	else if (bias <= -8.0f)
		offset = -128;
	else
		offset = (int)(bias * 16.0f);

	pspGupEmit(ctx, pspGupCommand(PSP_GUP_TEX_LEVEL, (((unsigned int)(offset)) << 16) | mode));
}

static inline void sceGupTexSlope(SceGupContext *ctx, float slope)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_TEX_LOD_SLOPE, pspGupFloat24(slope)));
}

static inline void sceGupTexSync(SceGupContext *ctx)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_TEX_SYNC, 0));
}

static inline void sceGupTexEnvColor(SceGupContext *ctx, unsigned int color)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_TEX_ENV_COLOR, color));
}

static inline void sceGupClutLoad(SceGupContext *ctx, int num_blocks, const void *cbp)
{
	if (!pspGupReserve(ctx, 3))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_CLUT_BUF_PTR, ((uintptr_t)cbp));
	*ctx->current++ = pspGupCommand(PSP_GUP_CLUT_BUF_WIDTH, (((uintptr_t)cbp) >> 8) & 0xf0000);
	*ctx->current++ = pspGupCommand(PSP_GUP_CLUT_LOAD, num_blocks);
}

static inline void sceGupClutMode(SceGupContext *ctx, unsigned int cpsm, unsigned int shift,
                                  unsigned int mask, unsigned int csa)
{
	unsigned int argument = (cpsm) | (shift << 2) | (mask << 8) | (csa << 16);
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_CLUT_FORMAT, argument));
}

static inline void sceGupCopyImage(SceGupContext *ctx, int psm, int sx, int sy, int width, int height, int srcw, void *src, int dx, int dy,
                                   int destw, void *dest)
{
	if (!pspGupReserve(ctx, 8))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_TRANSFER_SRC, ((uintptr_t)src));
	*ctx->current++ = pspGupCommand(PSP_GUP_TRANSFER_SRC_W, ((((uintptr_t)src) & 0xff000000) >> 8) | srcw);
	*ctx->current++ = pspGupCommand(PSP_GUP_TRANSFER_SRC_OFFSET, (sy << 10) | sx);
	*ctx->current++ = pspGupCommand(PSP_GUP_TRANSFER_DST, ((uintptr_t)dest));
	*ctx->current++ = pspGupCommand(PSP_GUP_TRANSFER_DST_W, ((((uintptr_t)dest) & 0xff000000) >> 8) | destw);
	*ctx->current++ = pspGupCommand(PSP_GUP_TRANSFER_DST_OFFSET, (dy << 10) | dx);
	*ctx->current++ = pspGupCommand(PSP_GUP_TRANSFER_SIZE, ((height - 1) << 10) | (width - 1));
	*ctx->current++ = pspGupCommand(PSP_GUP_TRANSFER_START, psm == GU_PSM_8888);
}

/** Set the framebuffer and pixel format without modifying GU display state. */
static inline void sceGupDrawBufferList(SceGupContext *ctx, int psm, void *fbp, int fbw)
{
	if (!pspGupReserve(ctx, 3))
		return;
	ctx->state.draw_format = psm;
	*ctx->current++ = pspGupCommand(PSP_GUP_FRAMEBUF_PIX_FORMAT, psm);
	*ctx->current++ = pspGupCommand(PSP_GUP_FRAME_BUF_PTR, (uintptr_t)fbp);
	*ctx->current++ = pspGupCommand(PSP_GUP_FRAME_BUF_WIDTH, ((((uintptr_t)fbp) & 0xff000000) >> 8) | fbw);
}

static inline void sceGupDepthBuffer(SceGupContext *ctx, void *zbp, int zbw)
{
	if (!pspGupReserve(ctx, 2))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_Z_BUF_PTR, ((uintptr_t)zbp));
	*ctx->current++ = pspGupCommand(PSP_GUP_Z_BUF_WIDTH, ((((uintptr_t)zbp) & 0xff000000) >> 8) | zbw);
}

/** Record vertex setup once followed by primcount (1..65535) draws. */
static inline void sceGupDrawArrayN(SceGupContext *ctx, int primitive_type, int vertex_type, int vcount, int primcount,
                                    const void *indices, const void *vertices)
{
#ifndef PSPGUP_GU_INTERNAL
	if ((unsigned int)primcount > 65535)
	{
		ctx->start = NULL;
		return;
	}
#endif
	if (!pspGupReserve(ctx, primcount + pspGupVertexWords(vertex_type, indices, vertices)))
		return;
	pspGupVertexData(ctx, vertex_type, indices, vertices);
	if (primcount > 0)
	{
		int i;
		for (i = 0; i < primcount; i++)
			*ctx->current++ = pspGupCommand(PSP_GUP_PRIM, (primitive_type << 16) | vcount);
	}
}

static inline void sceGupDrawBezier(SceGupContext *ctx, int vertex_type, int ucount, int vcount,
                                    const void *indices, const void *vertices)
{
	if (!pspGupReserve(ctx, 1 + pspGupVertexWords(vertex_type, indices, vertices)))
		return;
	pspGupVertexData(ctx, vertex_type, indices, vertices);
	*ctx->current++ = pspGupCommand(PSP_GUP_BEZIER, (vcount << 8) | ucount);
}

static inline void sceGupDrawSpline(SceGupContext *ctx, int vertex_type, int ucount, int vcount, int uedge, int vedge,
                                    const void *indices, const void *vertices)
{
	if (!pspGupReserve(ctx, 1 + pspGupVertexWords(vertex_type, indices, vertices)))
		return;
	pspGupVertexData(ctx, vertex_type, indices, vertices);
	*ctx->current++ = pspGupCommand(PSP_GUP_SPLINE, (vedge << 18) | (uedge << 16) | (vcount << 8) | ucount);
}

static inline void sceGupPatchDivide(SceGupContext *ctx, unsigned int ulevel, unsigned int vlevel)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_PATCH_DIVISION, (vlevel << 8) | ulevel));
}

static inline void sceGupPatchFrontFace(SceGupContext *ctx, unsigned int mode)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_PATCH_FACING, mode));
}

static inline void sceGupPatchPrim(SceGupContext *ctx, int prim)
{
	if (!pspGupReserve(ctx, 1))
		return;
	switch (prim)
	{
	case GU_POINTS:
		*ctx->current++ = pspGupCommand(PSP_GUP_PATCH_PRIMITIVE, 2);
		break;
	case GU_LINE_STRIP:
		*ctx->current++ = pspGupCommand(PSP_GUP_PATCH_PRIMITIVE, 1);
		break;
	case GU_TRIANGLE_STRIP:
		*ctx->current++ = pspGupCommand(PSP_GUP_PATCH_PRIMITIVE, 0);
		break;
	}
}

static inline void sceGupViewport(SceGupContext *ctx, int cx, int cy, int width, int height)
{
	if (!pspGupReserve(ctx, 4))
		return;
	float sx = width * 0.5f;
	float sy = height * -0.5f;

	*ctx->current++ = pspGupCommand(PSP_GUP_VIEWPORT_X_SCALE, pspGupFloat24(sx));
	*ctx->current++ = pspGupCommand(PSP_GUP_VIEWPORT_Y_SCALE, pspGupFloat24(sy));
	*ctx->current++ = pspGupCommand(PSP_GUP_VIEWPORT_X_CENTER, pspGupFloat24(cx));
	*ctx->current++ = pspGupCommand(PSP_GUP_VIEWPORT_Y_CENTER, pspGupFloat24(cy));
}

static inline void sceGupOffset(SceGupContext *ctx, unsigned int x, unsigned int y)
{
	if (!pspGupReserve(ctx, 2))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_OFFSET_X, x << 4);
	*ctx->current++ = pspGupCommand(PSP_GUP_OFFSET_Y, y << 4);
}

static inline void sceGupDepthFunc(SceGupContext *ctx, int function)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_Z_TEST, function));
}

static inline void sceGupFrontFace(SceGupContext *ctx, int order)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_CULL, order ? 0 : 1));
}

static inline void sceGupFog(SceGupContext *ctx, float near, float far, unsigned int color)
{
	if (!pspGupReserve(ctx, 3))
		return;
	float distance = far - near;

	if (distance)
		distance = 1.0f / distance;

	*ctx->current++ = pspGupCommand(PSP_GUP_FOG_COLOR, color);
	*ctx->current++ = pspGupCommand(PSP_GUP_FOG1, pspGupFloat24(far));
	*ctx->current++ = pspGupCommand(PSP_GUP_FOG2, pspGupFloat24(distance));
}

static inline void sceGupStencilFunc(SceGupContext *ctx, int func, int ref, int mask)
{
	int arg = func | ((ref & 0xff) << 8) | ((mask & 0xff) << 16);
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_STENCIL_TEST, arg));
}

static inline void sceGupStencilOp(SceGupContext *ctx, int fail, int zfail, int zpass)
{
	int arg = fail | (zfail << 8) | (zpass << 16);
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_STENCIL_OP, arg));
}

static inline void sceGupColorFunc(SceGupContext *ctx, int func, unsigned int color, unsigned int mask)
{
	if (!pspGupReserve(ctx, 3))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_COLOR_TEST, func & 0x03);
	*ctx->current++ = pspGupCommand(PSP_GUP_COLOR_REF, color);
	*ctx->current++ = pspGupCommand(PSP_GUP_COLOR_TESTMASK, mask);
}

static inline void sceGupBlendFunc(SceGupContext *ctx, int op, int src, int dest,
                                   unsigned int srcfix, unsigned int destfix)
{
	if (!pspGupReserve(ctx, 3))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_BLEND_MODE, src | (dest << 4) | (op << 8));
	*ctx->current++ = pspGupCommand(PSP_GUP_BLEND_FIXED_A, srcfix);
	*ctx->current++ = pspGupCommand(PSP_GUP_BLEND_FIXED_B, destfix);
}

static inline void sceGupLogicalOp(SceGupContext *ctx, int op)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_LOGIC_OP, op & 0x0f));
}

static inline void sceGupSetDither(SceGupContext *ctx, const ScePspIMatrix4 *matrix)
{
	if (!pspGupReserve(ctx, 4))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_DITH0, (matrix->x.x & 0x0f) | ((matrix->x.y & 0x0f) << 4) | ((matrix->x.z & 0x0f) << 8) | ((matrix->x.w & 0x0f) << 12));
	*ctx->current++ = pspGupCommand(PSP_GUP_DITH1, (matrix->y.x & 0x0f) | ((matrix->y.y & 0x0f) << 4) | ((matrix->y.z & 0x0f) << 8) | ((matrix->y.w & 0x0f) << 12));
	*ctx->current++ = pspGupCommand(PSP_GUP_DITH2, (matrix->z.x & 0x0f) | ((matrix->z.y & 0x0f) << 4) | ((matrix->z.z & 0x0f) << 8) | ((matrix->z.w & 0x0f) << 12));
	*ctx->current++ = pspGupCommand(PSP_GUP_DITH3, (matrix->w.x & 0x0f) | ((matrix->w.y & 0x0f) << 4) | ((matrix->w.z & 0x0f) << 8) | ((matrix->w.w & 0x0f) << 12));
}

/** @cond INTERNAL */
static inline void pspGupMatrix4x3(SceGupContext *ctx, unsigned int command, const ScePspFMatrix4 *matrix)
{
	const float *m = (const float *)matrix;
	for (int i = 0; i < 16; i += 4)
	{
		*ctx->current++ = pspGupCommand(command, pspGupFloat24(m[i]));
		*ctx->current++ = pspGupCommand(command, pspGupFloat24(m[i + 1]));
		*ctx->current++ = pspGupCommand(command, pspGupFloat24(m[i + 2]));
	}
}
/** @endcond */

static inline void sceGupSetMatrix(SceGupContext *ctx, int type, const ScePspFMatrix4 *matrix)
{
	if (!pspGupReserve(ctx, type == GU_PROJECTION ? 17 : 13))
		return;

	switch (type)
	{
	case GU_PROJECTION:
	{
		const float *m = (const float *)matrix;
		*ctx->current++ = pspGupCommand(PSP_GUP_PROJ_MATRIX_NUMBER, 0);
		for (int i = 0; i < 16; ++i)
			*ctx->current++ = pspGupCommand(PSP_GUP_PROJ_MATRIX_DATA, pspGupFloat24(m[i]));
		break;
	}
	case GU_VIEW:
		*ctx->current++ = pspGupCommand(PSP_GUP_VIEW_MATRIX_NUMBER, 0);
		pspGupMatrix4x3(ctx, PSP_GUP_VIEW_MATRIX_DATA, matrix);
		break;
	case GU_MODEL:
		*ctx->current++ = pspGupCommand(PSP_GUP_WORLD_MATRIX_NUMBER, 0);
		pspGupMatrix4x3(ctx, PSP_GUP_WORLD_MATRIX_DATA, matrix);
		break;
	case GU_TEXTURE:
		*ctx->current++ = pspGupCommand(PSP_GUP_TGEN_MATRIX_NUMBER, 0);
		pspGupMatrix4x3(ctx, PSP_GUP_TGEN_MATRIX_DATA, matrix);
		break;
	}
}

static inline void sceGupBoneMatrix(SceGupContext *ctx, unsigned int index, const ScePspFMatrix4 *matrix)
{
	if (!pspGupReserve(ctx, 13))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_BONE_MATRIX_NUMBER, index * 12);
	pspGupMatrix4x3(ctx, PSP_GUP_BONE_MATRIX_DATA, matrix);
}

static inline void sceGupMorphWeight(SceGupContext *ctx, int index, float weight)
{
	sceGupSendCommandf(ctx, PSP_GUP_MORPH_WEIGHT0 + index, weight);
}


static inline void sceGupAmbient(SceGupContext *ctx, unsigned int color)
{
	if (!pspGupReserve(ctx, 2))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_AMBIENT_LIGHT_COLOR, (color));
	*ctx->current++ = pspGupCommand(PSP_GUP_AMBIENT_LIGHT_ALPHA, (color >> 24));
}

static inline void sceGupAmbientColor(SceGupContext *ctx, unsigned int color)
{
	if (!pspGupReserve(ctx, 2))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_AMBIENT_COLOR, color);
	*ctx->current++ = pspGupCommand(PSP_GUP_AMBIENT_ALPHA, color >> 24);
}

static inline void sceGupColorMaterial(SceGupContext *ctx, int components)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_MATERIAL_COLOR, components));
}

static inline void sceGupMaterial(SceGupContext *ctx, int mode, int color)
{
	if (!pspGupReserve(ctx, ((mode & GU_AMBIENT) ? 2 : 0) + !!(mode & GU_DIFFUSE) + !!(mode & GU_SPECULAR)))
		return;
	if (mode & GU_AMBIENT) {
		*ctx->current++ = pspGupCommand(PSP_GUP_AMBIENT_COLOR, color);
		*ctx->current++ = pspGupCommand(PSP_GUP_AMBIENT_ALPHA, color >> 24);
	}

	if (mode & GU_DIFFUSE)
		*ctx->current++ = pspGupCommand(PSP_GUP_MATERIAL_DIFFUSE, color);

	if (mode & GU_SPECULAR)
		*ctx->current++ = pspGupCommand(PSP_GUP_MATERIAL_SPECULAR, color);
}

static inline void sceGupColor(SceGupContext *ctx, unsigned int color)
{
	sceGupMaterial(ctx, GU_AMBIENT | GU_DIFFUSE | GU_SPECULAR, color);
}

static inline void sceGupModelColor(SceGupContext *ctx, unsigned int emissive, unsigned int ambient,
                                    unsigned int diffuse, unsigned int specular)
{
	if (!pspGupReserve(ctx, 5))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_MATERIAL_EMISSIVE, emissive);
	*ctx->current++ = pspGupCommand(PSP_GUP_MATERIAL_DIFFUSE, diffuse);
	*ctx->current++ = pspGupCommand(PSP_GUP_AMBIENT_COLOR, ambient);
	*ctx->current++ = pspGupCommand(PSP_GUP_AMBIENT_ALPHA, ambient >> 24);
	*ctx->current++ = pspGupCommand(PSP_GUP_MATERIAL_SPECULAR, specular);
}

static inline void sceGupSpecular(SceGupContext *ctx, float power)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_MATERIAL_SPECULAR_COEF, pspGupFloat24(power)));
}

static inline void sceGupLight(SceGupContext *ctx, int light, int type,
                               int components, const ScePspFVector3 *position)
{
	if (!pspGupReserve(ctx, 4))
		return;
	int offset = light * 3;
	int ltype;

	if (components == GU_POWERED_DIFFUSE) {
		ltype = 2;
	} else if (components == GU_DIFFUSE_AND_SPECULAR) {
		ltype = 1;
	} else {
		ltype = 0;
	}

	// Light position
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_X + offset, pspGupFloat24(position->x));
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_Y + offset, pspGupFloat24(position->y));
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_Z + offset, pspGupFloat24(position->z));
	// Light type and components
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT_TYPE0 + light, ((type & GU_AMBIENT_AND_DIFFUSE) << 8) | ltype);
}

static inline void sceGupLightAtt(SceGupContext *ctx, int light, float atten0, float atten1, float atten2)
{
	if (!pspGupReserve(ctx, 3))
		return;
	int offset = light * 3;

	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_CONSTANT_ATTEN + offset, pspGupFloat24(atten0));
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_LINEAR_ATTEN + offset, pspGupFloat24(atten1));
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_QUADRATIC_ATTEN + offset, pspGupFloat24(atten2));
}

static inline void sceGupLightColor(SceGupContext *ctx, int light, int component, unsigned int color)
{
	int offset = light * 3;
	if (component == GU_DIFFUSE)
	{
		sceGupSendCommandi(ctx, PSP_GUP_LIGHT0_DIFFUSE + offset, color);
		return;
	}
	switch (component)
	{
	case GU_AMBIENT:
		sceGupSendCommandi(ctx, PSP_GUP_LIGHT0_AMBIENT + offset, color);
		break;
	case GU_SPECULAR:
		sceGupSendCommandi(ctx, PSP_GUP_LIGHT0_SPECULAR + offset, color);
		break;
	case GU_AMBIENT_AND_DIFFUSE:
		pspGupEmitPair(ctx, pspGupCommand(PSP_GUP_LIGHT0_AMBIENT + offset, color),
		                pspGupCommand(PSP_GUP_LIGHT0_DIFFUSE + offset, color));
		break;
	case GU_DIFFUSE_AND_SPECULAR:
		pspGupEmitPair(ctx, pspGupCommand(PSP_GUP_LIGHT0_DIFFUSE + offset, color),
		                pspGupCommand(PSP_GUP_LIGHT0_SPECULAR + offset, color));
		break;
	}
}

static inline void sceGupLightSpot(SceGupContext *ctx, int light, const ScePspFVector3 *direction,
                                   float exponent, float cutoff)
{
	if (!pspGupReserve(ctx, 5))
		return;
	int offset = light * 3;
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_EXPONENT_ATTEN + light, pspGupFloat24(exponent));
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_CUTOFF_ATTEN + light, pspGupFloat24(cutoff));

	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_DIRECTION_X + offset, pspGupFloat24(direction->x));
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_DIRECTION_Y + offset, pspGupFloat24(direction->y));
	*ctx->current++ = pspGupCommand(PSP_GUP_LIGHT0_DIRECTION_Z + offset, pspGupFloat24(direction->z));
}

static inline void sceGupLightMode(SceGupContext *ctx, int mode)
{
	pspGupEmit(ctx, pspGupCommand(PSP_GUP_LIGHT_MODE, mode));
}

/** Set the target extent for unscissored clears and scissor disable.
 * Both dimensions must be in [1, 1024]. Defaults to 480 x 272. No display registers are changed.
 */
static inline void sceGupSetDrawSize(SceGupContext *ctx, int width, int height)
{
	if (width < 1 || width > 1024 || height < 1 || height > 1024)
	{
		ctx->start = NULL;
		return;
	}
	ctx->state.width = width;
	ctx->state.height = height;
}

/** @cond INTERNAL */
static inline void pspGupScissorRegion(SceGupContext *ctx, int start, int end)
{
	if (!pspGupReserve(ctx, 4))
		return;
	*ctx->current++ = pspGupCommand(PSP_GUP_SCISSOR1, start);
	*ctx->current++ = pspGupCommand(PSP_GUP_SCISSOR2, end);
	*ctx->current++ = pspGupCommand(PSP_GUP_REGION1, 0);
	*ctx->current++ = pspGupCommand(PSP_GUP_REGION2, end);
}
/** @endcond */

static inline void sceGupScissor(SceGupContext *ctx, int x, int y, int w, int h)
{
	SceGupState *context = &ctx->state;

	context->scissor_start = ((unsigned int)y << 10) | x;
	context->scissor_end = ((unsigned int)(y + h - 1) << 10) | (x + w - 1);

	if (context->scissor_enable)
		pspGupScissorRegion(ctx, context->scissor_start, context->scissor_end);
}

/** @cond INTERNAL */
// GU tracks status and display dimensions globally across nested lists.
// Standalone packets keep both local to the caller's context.
static inline void pspGupSetStatus(SceGupContext *ctx, int state, int enabled,
                                   int *status, int width, int height)
{
	static const unsigned char commands[GU_MAX_STATUS] = {
		PSP_GUP_ALPHA_TEST_ENABLE, // GU_ALPHA_TEST
		PSP_GUP_Z_TEST_ENABLE, // GU_DEPTH_TEST
		0, // GU_SCISSOR_TEST
		PSP_GUP_STENCIL_TEST_ENABLE, // GU_STENCIL_TEST
		PSP_GUP_ALPHA_BLEND_ENABLE, // GU_BLEND
		PSP_GUP_CULL_FACE_ENABLE, // GU_CULL_FACE
		PSP_GUP_DITHER_ENABLE, // GU_DITHER
		PSP_GUP_FOG_ENABLE, // GU_FOG
		PSP_GUP_DEPTH_CLIP_ENABLE, // GU_CLIP_PLANES
		PSP_GUP_TEXTURE_ENABLE, // GU_TEXTURE_2D
		PSP_GUP_LIGHTING_ENABLE, // GU_LIGHTING
		PSP_GUP_LIGHT_ENABLE0, // GU_LIGHT0
		PSP_GUP_LIGHT_ENABLE1, // GU_LIGHT1
		PSP_GUP_LIGHT_ENABLE2, // GU_LIGHT2
		PSP_GUP_LIGHT_ENABLE3, // GU_LIGHT3
		PSP_GUP_ANTI_ALIAS_ENABLE, // GU_LINE_SMOOTH
		PSP_GUP_PATCH_CULL_ENABLE, // GU_PATCH_CULL_FACE
		PSP_GUP_COLOR_TEST_ENABLE, // GU_COLOR_TEST
		PSP_GUP_LOGIC_OP_ENABLE, // GU_COLOR_LOGIC_OP
		PSP_GUP_NORMAL_REVERSE, // GU_FACE_NORMAL_REVERSE
		PSP_GUP_PATCH_FACING, // GU_PATCH_FACE
		0, // GU_FRAGMENT_2X
	};

	if ((unsigned int)state >= GU_MAX_STATUS)
		return;
	SceGupState *s = &ctx->state;
	if (commands[state])
		sceGupSendCommandi(ctx, commands[state], enabled);
	else if (state == GU_SCISSOR_TEST)
	{
		s->scissor_enable = enabled;
		if (enabled)
			pspGupScissorRegion(ctx, s->scissor_start, s->scissor_end);
		else
			pspGupScissorRegion(ctx, 0, ((unsigned int)(height - 1) << 10) | (width - 1));
	}
	else // GU_FRAGMENT_2X
	{
		s->fragment_2x = enabled << 16;
		sceGupSendCommandi(ctx, PSP_GUP_TEX_FUNC, s->fragment_2x | s->texture_function);
	}

	if (enabled)
		*status |= 1 << state;
	else
		*status &= ~(1 << state);
}
/** @endcond */

static inline void sceGupSetStatus(SceGupContext *ctx, int state, int enabled)
{
	pspGupSetStatus(ctx, state, !!enabled, &ctx->state.status, ctx->state.width, ctx->state.height);
}

static inline void sceGupEnable(SceGupContext *ctx, int state)
{
	sceGupSetStatus(ctx, state, 1);
}

static inline void sceGupDisable(SceGupContext *ctx, int state)
{
	sceGupSetStatus(ctx, state, 0);
}

/** Return the status tracked by this packet, independent of GE state. */
static inline int sceGupGetStatus(const SceGupContext *ctx, int state)
{
	return (unsigned int)state < GU_MAX_STATUS ? (ctx->state.status >> state) & 1 : 0;
}

static inline int sceGupGetAllStatus(const SceGupContext *ctx)
{
	return ctx->state.status;
}

static inline void sceGupSetAllStatus(SceGupContext *ctx, int status)
{
	// Scissor uses four commands instead of one.
	if (!pspGupReserve(ctx, GU_MAX_STATUS + 3))
		return;
	for (int i = 0; i < GU_MAX_STATUS; ++i)
		sceGupSetStatus(ctx, i, (status >> i) & 1);
}

/** @cond INTERNAL */
static inline void pspGupClearSprites(SceGupContext *ctx, int flags, int width, int height)
{
	SceGupState *s = &ctx->state;
	if (s->scissor_enable)
	{
		width = (s->scissor_end & 1023) + 1;
		height = (s->scissor_end >> 10) + 1;
	}
	unsigned int color = s->clear_color & 0xffffff;
	switch (s->draw_format)
	{
	case GU_PSM_5650: break;
	case GU_PSM_5551: color |= s->clear_stencil << 31; break;
	case GU_PSM_4444: color |= s->clear_stencil << 28; break;
	case GU_PSM_8888: color |= s->clear_stencil << 24; break;
	default: color = 0; break;
	}

	unsigned int block = s->draw_format == GU_PSM_8888 ? 32 : 64;
	unsigned int count = 2;
	if (flags & GU_FAST_CLEAR_BIT)
		count = ((width + block - 1) / block) * 2;
	else
		block = width;

	// PSP_GUP_BASE/JUMP, three words per vertex, two CLEAR_MODEs and four draw words.
	if (!pspGupReserve(ctx, 8 + 3 * count))
		return;
	unsigned int *vertices = (unsigned int *)sceGupGetMemory(ctx, count * 12);
	for (unsigned int i = 0; i < count; ++i)
	{
		unsigned int x = ((i + 1) >> 1) * block;
		unsigned int y = (i & 1) ? height : 0;
		vertices[3 * i] = color;
		vertices[3 * i + 1] = (y << 16) | x;
		vertices[3 * i + 2] = s->clear_depth & 0xffff;
	}

	int mask = flags & (GU_COLOR_BUFFER_BIT | GU_STENCIL_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
	sceGupSendCommandi(ctx, PSP_GUP_CLEAR_MODE, (mask << 8) | 1);
	sceGupDrawArray(ctx, GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, count, NULL, vertices);
}

static inline void pspGupEndClear(SceGupContext *ctx)
{
	sceGupSendCommandi(ctx, PSP_GUP_CLEAR_MODE, 0);
}
/** @endcond */

/** Clear the scissor extent or the dimensions set by sceGupSetDrawSize.
 * Set the target pixel format first with sceGupDrawBufferList.
 */
static inline void sceGupClear(SceGupContext *ctx, int flags)
{
	pspGupClearSprites(ctx, flags, ctx->state.width, ctx->state.height);
	pspGupEndClear(ctx);
}

/** @} */
#endif
