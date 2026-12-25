/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"

void sceGuTexLevelMode(unsigned int mode, float bias)
{
#ifdef GU_DEBUG
	printf("sceGuTexLevelMode(%08X, %f);\n", mode, bias);
	assert(gu_init && "GU not initialized");
	assert((mode == GU_TEXTURE_AUTO || mode == GU_TEXTURE_CONST || mode == GU_TEXTURE_SLOPE) && "Invalid texture level mode");
#endif

	// Clamp to the signed 4.4 range before converting to an integer.
	int offset;
	if (bias >= 7.9375f)
		offset = 127;
	else if (bias <= -8.0f)
		offset = -128;
	else
		offset = (int)(bias * 16.0f);

	sendCommandi(TEX_LEVEL, (((unsigned int)(offset)) << 16) | mode);
}
