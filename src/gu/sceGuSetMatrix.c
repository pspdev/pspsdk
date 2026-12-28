/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuSetMatrix(int type, const ScePspFMatrix4 *matrix)
{
#ifdef GU_DEBUG
	printf("sceGuSetMatrix(%d, %p);\n", type, matrix);
	assert(gu_init && "GU not initialized");
	assert(type >= GU_PROJECTION && type <= GU_TEXTURE && "Invalid matrix type");
#endif

	sceGupSetMatrix(&gu_ctx->packet, type, matrix);
}
