/*
 * PSP Software Development Kit - http://www.pspdev.org
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * select.c - Socket wrappers to provide similar functions to normal unix
 *
 * Copyright (c) 2006 Rafael Cabezas <rafpsp@gmail.com>
 *
 * - 20070701 Alper Akcan "anhanguera" <distchx@yahoo.com>
 *            select EBADF fix
 * 
 */
#include <fcntl.h>
#include <errno.h>
#include <sys/select.h>
#include <psptypes.h>
#include <pspthreadman.h>
#include <pspnet_inet.h>

#include "fdman.h"

#define SELECT_POLLING_DELAY_IN_us	100
#define SCE_FD_SETSIZE 256
#define SCE_NFDBITS 32

/* Firmware socket IDs are independent of newlib's public fd_set size. */
typedef struct {
	uint32_t bits[SCE_FD_SETSIZE / SCE_NFDBITS];
} SceSocketFdSet;

#ifdef F_select
static int __poll_select(int n, fd_set *readfds, fd_set *writefds, fd_set *exceptfds)
{
	int fd, count;
	fd_set ready_readfds, ready_writefds, ready_exceptfds;
	SceKernelMppInfo info;

	FD_ZERO(&ready_readfds);
	FD_ZERO(&ready_writefds);
	FD_ZERO(&ready_exceptfds);

	info.size = sizeof(info);
	count = 0;

	for (fd = 0; fd < n; fd++)
	{
		if (__descriptormap[fd] != NULL) {
			switch(__descriptormap[fd]->type)
			{
				case __DESCRIPTOR_TYPE_PIPE:
					if (readfds && FD_ISSET(fd, readfds)) {
						if (sceKernelReferMsgPipeStatus(__descriptormap[fd]->descriptor, &info) == 0) {
							if (info.bufSize != info.freeSize) {
								FD_SET(fd, &ready_readfds);
								count++;
							}
						}
						else {
							FD_SET(fd, &ready_exceptfds);
							count++;
						}
					}
					if (writefds && FD_ISSET(fd, writefds)) {
						if (sceKernelReferMsgPipeStatus(__descriptormap[fd]->descriptor, &info) == 0) {
							if (info.freeSize > 0) {
								FD_SET(fd, &ready_writefds);
								count++;
							}
						}
						else {
							FD_SET(fd, &ready_exceptfds);
							count++;
						}
					}
					break;
				case __DESCRIPTOR_TYPE_FILE:
					if (readfds && FD_ISSET(fd, readfds)) {
						if (readfds && FD_ISSET(fd, readfds)) {
							/** Just set it for now */
							FD_SET(fd, &ready_readfds);
							count++;
						}
					} 
					break;
				case __DESCRIPTOR_TYPE_SOCKET: {
					int want_read = readfds && FD_ISSET(fd, readfds);
					int want_write = writefds && FD_ISSET(fd, writefds);
					int want_except = exceptfds && FD_ISSET(fd, exceptfds);
					if (!want_read && !want_write && !want_except)
						break;

					uint32_t sce_fd = __descriptormap[fd]->descriptor;
					if (sce_fd >= SCE_FD_SETSIZE) {
						errno = EBADF;
						return -1;
					}
					unsigned int word = sce_fd / SCE_NFDBITS;
					uint32_t bit = 1u << (sce_fd % SCE_NFDBITS);
					SceSocketFdSet scereadfds = {0}, scewritefds = {0}, sceexceptfds = {0};
					SceNetInetTimeval scetv = {0, 0};
					scereadfds.bits[word] = bit;
					scewritefds.bits[word] = bit;
					sceexceptfds.bits[word] = bit;

					/* The public firmware declaration uses fd_set *, but the
					   native bitmap has room for 256 socket IDs. */
					int sce_ret = sceNetInetSelect(sce_fd + 1,
						want_read ? (fd_set *)&scereadfds : NULL,
						want_write ? (fd_set *)&scewritefds : NULL,
						want_except ? (fd_set *)&sceexceptfds : NULL, &scetv);
					if (sce_ret < 0) {
						errno = sceNetInetGetErrno();
						return -1;
					}
					if (sce_ret > 0) {
						if (want_read && (scereadfds.bits[word] & bit)) {
							FD_SET(fd, &ready_readfds);
							count++;
						}
						if (want_write && (scewritefds.bits[word] & bit)) {
							FD_SET(fd, &ready_writefds);
							count++;
						}
						if (want_except && (sceexceptfds.bits[word] & bit)) {
							FD_SET(fd, &ready_exceptfds);
							count++;
						}
					}
					break;
				}
			}
		} else {
			/* anhanguera - 20070701
			 *
			 * here we know that, system has no idea about 'fd'. if caller requested
			 * information about 'fd', return '-1' and set errno to 'EBADF'. we should
			 * increse the count and set exceptfd for fd, but it is safe to obey select
			 * manual.
			 *
			 * from manual;
			 * On error, -1 is returned, and errno is set appropriately; the sets and
			 * timeout become undefined, so do not rely on their contents after an error.
			 */
			if ((readfds && FD_ISSET(fd, readfds)) ||
			    (writefds && FD_ISSET(fd, writefds)) ||
			    (exceptfds && FD_ISSET(fd, exceptfds))) {
				errno = EBADF;
				return -1;
			}
		}
	}

	if (count > 0) {
		if (readfds)
			*readfds   = ready_readfds;
		if (writefds)
			*writefds  = ready_writefds;
		if (exceptfds)
			*exceptfds = ready_exceptfds;
	}

	return count;
}

int	select(int n, fd_set *readfds, fd_set *writefds,
		   fd_set *exceptfds, struct timeval *timeout)
{
	int count;
	clock_t start_time, time;

	if (n < 0 || n > FD_SETSIZE || n > __FILENO_MAX) {
		errno = EINVAL;
		return -1;
	}
	
	start_time = clock();

	count = 0;
	
	if (timeout) {
		time = (timeout->tv_sec * CLOCKS_PER_SEC) + (timeout->tv_usec * (1*1000*1000/CLOCKS_PER_SEC));
	} 
	else {
		time = 0; 
	}
	
	for (;;) {
		count = __poll_select(n, readfds, writefds, exceptfds);
		/* If timeout == NULL, then don't timeout! */
		if ( (count > 0) || ((timeout != NULL) && ((clock() - start_time) >= time)) ) {
			break;
		}
		if (count < 0) {
			/* anhanguera - 20070701
			 * error, lets let the caller to handle error state
			 */
			break;
		}
		else {
			/* Nothing found, and not timed-out yet; let's yield for SELECT_POLLING_DELAY_IN_us, so we're not in a busy loop */
			sceKernelDelayThread(SELECT_POLLING_DELAY_IN_us);
		} 
	}
	
	if (count == 0) {
		if (readfds)
			FD_ZERO(readfds);
		if (writefds)
			FD_ZERO(writefds);
		if (exceptfds)
			FD_ZERO(exceptfds);
	}
	return count;
}
#endif


