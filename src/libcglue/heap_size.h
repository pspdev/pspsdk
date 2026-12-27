/* PSP Software Development Kit. Licensed under the BSD license, see LICENSE. */
#ifndef PSPSDK_LIBCGLUE_HEAP_SIZE_H
#define PSPSDK_LIBCGLUE_HEAP_SIZE_H

#include <stdint.h>

/* Compare in KiB before converting the reserve to bytes. Both the conversion
   and the subtraction must fit even when another PRX owns most user memory. */
static inline uint32_t automatic_heap_size(uint32_t available, uint32_t reserve_kb)
{
	if (reserve_kb > available / 1024u)
		return 0;

	return available - reserve_kb * 1024u;
}

#endif
