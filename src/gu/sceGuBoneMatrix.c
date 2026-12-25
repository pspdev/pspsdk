/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuBoneMatrix(unsigned int index, const ScePspFMatrix4 *matrix)
{
#ifdef GU_DEBUG
	printf("sceGuBoneMatrix(%d, %p);\n", index, matrix);
	assert(gu_init && "GU not initialized");
	assert(index < 8 && "Invalid bone matrix index");
#endif

	sceGupBoneMatrix(&gu_ctx->packet, index, matrix);
}
