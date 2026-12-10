/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * pspaudiorouting.h - Interface to sceAudioRouting.
 *
 * Copyright (c) 2007 Alexander Berl <raphael@fx-world.org>
 *
 */
#ifndef __PSPAUDIOROUTING_H__
#define __PSPAUDIOROUTING_H__

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file pspaudiorouting.h
 *
 * Kernel NID randomization was introduced in firmware 3.70, with the
 * last changes occurring in firmware 6.60. Firmware 6.61 retains the
 * 6.60 NIDs.
 *
 * PSPSDK kernel stubs use the earliest known NIDs for compatibility
 * with custom firmware (CFW) NID resolvers. If the CFW resolver does not
 * support a particular import, use firmware-specific stubs or import.S.
 */

/**
 * Set routing mode.
 *
 * @param mode The routing mode to set (0 through 3).
 *
 * @return The previous routing mode on success, or `0x802C01FE` if the
 * mode is invalid. An invalid mode leaves the current routing mode unchanged.
*/
int sceAudioRoutingSetMode( int mode );

/**
 * Get routing mode.
 *
 * @return the current routing mode.
*/
int sceAudioRoutingGetMode(void);

/** Get the current routing volume mode.
 *
 * @return The current routing volume mode.
 */
int sceAudioRoutingGetVolumeMode(void);

/** Set the routing volume mode.
 *
 * @param vol_mode The routing volume mode to set (`0` or `1`).
 *
 * @return `0` on success, or `0x802C01FE` if the mode is invalid.
 * An invalid mode leaves the current routing volume mode unchanged.
 */
int sceAudioRoutingSetVolumeMode(int vol_mode);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __PSPAUDIOROUTING_H__ */

