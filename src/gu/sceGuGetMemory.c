/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void *sceGuGetMemory(int size)
{
	if (size < 0)
		return NULL;
	void *data = sceGupGetMemory(&gu_ctx->packet, size);
	_sceGuUpdateStallAddr();
	return data;
}
