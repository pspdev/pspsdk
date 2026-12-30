/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuEnable(int state)
{
#ifdef GU_DEBUG
	printf("sceGuEnable(%d);\n", state);
	assert(gu_init && "GU not initialized");
	assert(state >= 0 && state < GU_MAX_STATUS && "Invalid enable state");
#endif

	pspGupSetStatus(&gu_ctx->packet, state, 1, &gu_states, gu_draw_buffer.width, gu_draw_buffer.height);
}
