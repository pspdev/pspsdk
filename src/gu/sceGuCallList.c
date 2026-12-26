/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

int sceGuCallList(const void *list)
{
#ifdef GU_DEBUG
	printf("sceGuCallList(%p);\n", list);
	assert(gu_init && "GU not initialized");
#endif

	if (gu_call_mode == GU_CALL_SIGNAL)
		sceGupPutSignalCall(&gu_ctx->packet, list);
	else
		sceGupPutCall(&gu_ctx->packet, list);

	return _sceGuUpdateStallAddr();
}
