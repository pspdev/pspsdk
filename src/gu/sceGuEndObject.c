/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

int sceGuEndObject(void)
{
#ifdef GU_DEBUG
	printf("sceGuEndObject();\n");
	assert(gu_init && "GU not initialized");
	assert(gu_ctx->packet.objects.depth > 0 && "Object stack underflow");
#endif

	int depth = sceGupEndObject(&gu_ctx->packet);
	if (depth < 0)
		return depth;

	int res = _sceGuUpdateStallAddr();
	return res < 0 ? res : depth;
}
