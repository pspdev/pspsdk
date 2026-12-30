/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuSetDither(const ScePspIMatrix4 *matrix)
{
#ifdef GU_DEBUG
	printf("sceGuSetDither(%p);\n", matrix);
	assert(gu_init && "GU not initialized");
#endif

	sceGupSetDither(&gu_ctx->packet, matrix);
}
