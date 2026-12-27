/* PSP Software Development Kit. Licensed under the BSD license, see LICENSE. */
#include "../src/libcglue/heap_size.h"
#include <stdio.h>

int main(void)
{
	static const struct {
		uint32_t available, reserve_kb, expected;
	} cases[] = {
		{ 256 * 1024, 512, 0 }, /* Second PRX on a low-memory PSP. */
		{ 0, 512, 0 },
		{ 512 * 1024 - 1, 512, 0 },
		{ 512 * 1024, 512, 0 },
		{ 512 * 1024 + 1, 512, 1 },
		{ 1024 * 1024, 512, 512 * 1024 },
		{ 12345, 0, 12345 },
		{ 12345, 4, 8249 },
		{ UINT32_MAX, UINT32_MAX / 1024, 1023 },
		{ UINT32_MAX, UINT32_MAX / 1024 + 1, 0 },
		{ 4096, UINT32_MAX, 0 }
	};

	for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
		uint32_t size = automatic_heap_size(cases[i].available, cases[i].reserve_kb);
		if (size != cases[i].expected) {
			fprintf(stderr, "Automatic heap size mismatch in case %u\n", i);
			return 1;
		}
	}
	return 0;
}
