/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuScissor(int x, int y, int w, int h)
{
#ifdef GU_DEBUG
	printf("sceGuScissor(%d, %d, %d, %d);\n", x, y, w, h);
	assert(gu_init && "GU not initialized");
	assert(w > 0 && h > 0 && "Invalid scissor dimensions");
	assert(x >= 0 && y >= 0 && "Invalid scissor position");
	assert(x + w <= 1024 && y + h <= 1024 && "Scissor region too large");
#endif

	sceGupScissor(&gu_ctx->packet, x, y, w, h);
}
