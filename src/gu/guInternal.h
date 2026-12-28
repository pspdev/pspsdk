/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Copyright (c) 2005 Jesper Svennevid
 */

#ifndef __guInternal_h__
#define __guInternal_h__

#include "pspgu.h"
// The legacy sceGuStart API has no buffer size. Only libpspgu's own
// translation units omit packet capacity checks. Public GUP stays bounded.
#define PSPGUP_GU_INTERNAL
#include "pspgup.h"
#undef PSPGUP_GU_INTERNAL

#ifdef GU_DEBUG
#include <assert.h>
#include <stdio.h>
#endif

typedef struct
{
	GuCallback sig;
	GuCallback fin;
	short signal_history[16];
	int signal_offset;
	int kernel_event_flag;
	int ge_callback_id;

	GuSwapBuffersCallback swapBuffersCallback;
	int swapBuffersBehaviour;
} GuSettings;

typedef struct GuContext
{
	SceGupContext packet;
	struct GuContext *parent;
	int mode;
	int active;
} GuContext;

typedef struct
{
	int pixel_size;
	int frame_width;
	void *frame_buffer;
	void *disp_buffer;
	void *depth_buffer;
	int depth_width;
	int width;
	int height;
} GuDrawBuffer;

#define GU_CONTEXT_COUNT (GU_SEND_CACHED + 1)
extern GuContext gu_contexts[GU_CONTEXT_COUNT];
extern int ge_list_executed[2];
extern void *ge_edram_address;
extern GuSettings gu_settings;
extern GuContext *gu_ctx;
extern int gu_init;
extern int gu_first_start;
extern int gu_display_on;
extern int gu_call_mode;
extern int gu_states;
extern GuDrawBuffer gu_draw_buffer;

void callbackSig(int id, void *arg);
void callbackFin(int id, void *arg);

static inline int _sceGuUpdateStallAddr(void)
{
	// GU_DIRECT is zero. Keep the GE stalled until all jumps are patched.
	if ((gu_ctx->mode | gu_ctx->packet.objects.depth) == 0)
	{
		int res = sceGeListUpdateStallAddr(ge_list_executed[0], gu_ctx->packet.current);
		if (res < 0)
			return res;
	}
	return 0;
}

#endif
