/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuTexOffset(float u, float v)
{
#ifdef GU_DEBUG
	printf("sceGuTexOffset(%f, %f);\n", u, v);
	assert(gu_init && "GU not initialized");
#endif

	SceGupContext packet = guPacket();
	sceGupTexOffset(&packet, u, v);
	gu_list->current = packet.current;
}
