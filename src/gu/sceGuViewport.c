/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuViewport(int cx, int cy, int width, int height)
{
#ifdef GU_DEBUG
	printf("sceGuViewport(%d, %d, %d, %d);\n", cx, cy, width, height);
	assert(gu_init && "GU not initialized");
	assert(width > 0 && height > 0 && "Invalid viewport dimensions");
	assert(width <= 4096 && height <= 4096 && "Viewport dimensions too large");
	assert(cx >= 0 && cx <= 4095 && "Invalid viewport X coordinate");
	assert(cy >= 0 && cy <= 4095 && "Invalid viewport Y coordinate");
#endif

	sceGupViewport(&gu_ctx->packet, cx, cy, width, height);
}
