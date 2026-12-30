/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuClear(int flags)
{
#ifdef GU_DEBUG
	printf("sceGuClear(%d);\n", flags);
	assert(gu_init && "GU not initialized");
	assert(flags >= 0 && "Invalid clear flags");
	assert((flags & ~(GU_COLOR_BUFFER_BIT | GU_STENCIL_BUFFER_BIT | GU_DEPTH_BUFFER_BIT | GU_FAST_CLEAR_BIT)) == 0 && "Invalid clear flags");
#endif

	pspGupClearSprites(&gu_ctx->packet, flags, gu_draw_buffer.width, gu_draw_buffer.height);
	// Preserve the stall point immediately after the sprite draw.
	_sceGuUpdateStallAddr();
	pspGupEndClear(&gu_ctx->packet);
}
