/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuDepthRange(int near, int far)
{
#ifdef GU_DEBUG
	printf("sceGuDepthRange(%d, %d);\n", near, far);
	assert(gu_init && "GU not initialized");
	assert(near >= 0 && near <= 65535 && "Invalid near plane");
	assert(far >= 0 && far <= 65535 && "Invalid far plane");
#endif

	sceGupDepthRange(&gu_ctx->packet, near, far);
}
