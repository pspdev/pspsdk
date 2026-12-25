/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#include "guInternal.h"
#include <pspdisplay.h>
#include <pspuser.h>

int sceGuFinishId(unsigned int id)
{
#ifdef GU_DEBUG
	printf("sceGuFinishId(%08X);\n", id);
	assert(gu_init && "GU not initialized");
#endif

	int ret;
	int intr;

	switch (gu_ctx->mode)
	{
	case GU_DIRECT:
		sceGupPutFinish(&gu_ctx->packet, id);
		ret = _sceGuUpdateStallAddr();
		if (ret < 0)
		{
			return ret;
		}
		break;
	case GU_SEND:
		sceGupPutFinish(&gu_ctx->packet, id);
		break;
	case GU_CALL:
		if (gu_call_mode == GU_CALL_SIGNAL)
		{
			sendCommandi(SIGNAL, 0x12 << 16);
			sendCommandi(END, 0);
		}
		else
		{
			sceGupPutRet(&gu_ctx->packet);
		}
		break;
	default:
		return SCE_DISPLAY_ERROR_ARGUMENT;
	}

	int size = pspGupListSize(&gu_ctx->packet);

	intr = sceKernelCpuSuspendIntr();
	gu_ctx->active = 0;
	gu_ctx = gu_ctx->parent;
	sceKernelCpuResumeIntr(intr);
	return size;
}