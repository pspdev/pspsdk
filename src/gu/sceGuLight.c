/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuLight(int light, int type, int components, const ScePspFVector3 *position)
{
#ifdef GU_DEBUG
	printf("sceGuLight(%d, %d, %d, %p);\n", light, type, components, position);
	assert(gu_init && "GU not initialized");
	assert(light >= 0 && light <= 3 && "Invalid light index");
	assert(type >= GU_DIRECTIONAL && type <= GU_SPOTLIGHT && "Invalid light type");
	assert(((components >= GU_AMBIENT && components <= GU_DIFFUSE_AND_SPECULAR) ||
	        components == GU_POWERED_DIFFUSE) && "Invalid light components");
#endif

	sceGupLight(&gu_ctx->packet, light, type, components, position);
}
