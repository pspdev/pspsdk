/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuPatchPrim(int prim)
{
#ifdef GU_DEBUG
	printf("sceGuPatchPrim(%d);\n", prim);
	assert(gu_init && "GU not initialized");
	assert((prim == GU_POINTS || prim == GU_LINE_STRIP || prim == GU_TRIANGLE_STRIP) && "Invalid patch primitive");
#endif

	sceGupPatchPrim(&gu_ctx->packet, prim);
}
