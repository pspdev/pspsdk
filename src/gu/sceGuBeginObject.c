/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuBeginObject(int vertex_type, int count, const void *indices, const void *vertices)
{
#ifdef GU_DEBUG
	printf("sceGuBeginObject(%d, %d, %p, %p);\n", vertex_type, count, indices, vertices);
	assert(gu_init && "GU not initialized");
	assert(count > 0 && count <= 255 && (count % 8) == 0 && "Invalid vertex count - must be positive, <= 65535, and multiple of 8");
	assert(gu_ctx->packet.objects.depth < PSP_GUP_OBJECT_STACK_SIZE && "Object stack overflow");
#endif

	sceGupBeginObject(&gu_ctx->packet, vertex_type, count, indices, vertices);
}
