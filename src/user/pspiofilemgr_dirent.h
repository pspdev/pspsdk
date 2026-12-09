/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * pspiofilemgr_dirent.h - File attributes and directory entries.
 *
 * Copyright (c) 2005 Marcus R. Brown <mrbrown@ocgnet.org>
 * Copyright (c) 2005 James Forshaw <tyranid@gmail.com>
 * Copyright (c) 2005 John Kelley <ps2dev@kelley.ca>
 *
 */

/* Note: Some of the structures, types, and definitions in this file were
   extrapolated from symbolic debugging information found in the Japanese
   version of Puzzle Bobble. */

#ifndef PSPIOFILEMGR_DIRENT_H
#define PSPIOFILEMGR_DIRENT_H

#include <pspiofilemgr_stat.h>

/** FAT private directory information for compiled SDK versions >= 3.08.
 * Set size to sizeof(SceIoFatDirentPrivate) before passing it to sceIoDread.
 * When the compiled SDK version is unset or <= 3.07, firmware instead
 * writes the short name at offset 0 and the long name at offset 13,
 * without a size field. Do not interpret that layout using this type.
 */
typedef struct SceIoFatDirentPrivate {
	SceSize size;
	char s_name[13];
	char __padding__[3];
	char l_name[1024];
} SceIoFatDirentPrivate;

/** Describes a single directory entry */
typedef struct SceIoDirent {
	/** File status. */
	SceIoStat 	                 d_stat;
	/** File name. */
	char 		                 d_name[256];
	/** Optional device-specific output buffer. Set to NULL if not needed. */
	SceIoFatDirentPrivate*       d_private;
	int 		                 dummy;
} SceIoDirent;

#endif /* PSPIOFILEMGR_DIRENT_H */
