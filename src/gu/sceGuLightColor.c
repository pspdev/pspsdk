/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuLightColor(int light, int component, unsigned int color)
{
#ifdef GU_DEBUG
	printf("sceGuLightColor(%d, %d, 0x%08X);\n", light, component, color);
	assert(gu_init && "GU not initialized");
	assert(light >= 0 && light <= 3 && "Invalid light index");
	assert(component >= GU_AMBIENT && component <= GU_DIFFUSE_AND_SPECULAR && "Invalid light component");
#endif

	sceGupLightColor(&gu_ctx->packet, light, component, color);
}
