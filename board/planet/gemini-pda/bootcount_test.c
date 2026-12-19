// SPDX-License-Identifier: GPL-2.0
/*
 * Host-side self-check for the Gemini RTC bootcount encoding. It does NOT
 * build into U-Boot (not listed in any Makefile); it is a standalone host
 * program.
 *
 * Build and run from the U-Boot root:
 *   cc -std=c99 -O2 -Wall -Wextra -Werror \
 *      -I board/planet/gemini-pda \
 *      board/planet/gemini-pda/bootcount_test.c -o /tmp/bootcount_test
 *   /tmp/bootcount_test
 */

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include "bootcount_policy.h"

static unsigned int alarm_spar1(unsigned int dom, unsigned int hour,
				unsigned int min)
{
	return (dom << 11) | (hour << 6) | min;
}

int main(void)
{
	unsigned long count;
	unsigned int dom, hour, min;

	/* Every count, including a healthy-boot clear, survives a warm reset. */
	for (count = 0; count <= GEMINI_RTC_BOOTCOUNT_COUNT_MASK; count++) {
		unsigned int raw = gemini_bootcount_encode(count);

		assert((raw & ~GEMINI_RTC_BOOTCOUNT_COUNT_MASK) ==
		       GEMINI_RTC_BOOTCOUNT_MAGIC);
		assert(gemini_bootcount_decode(raw) == count);
	}
	assert(gemini_bootcount_encode(256) == 0x04ff);
	assert(gemini_bootcount_encode(ULONG_MAX) == 0x04ff);
	assert(gemini_bootcount_decode(0) == 0); /* Linux normal clear */

	/* The old valid-time-looking format is deliberately not migrated. */
	assert(gemini_bootcount_decode(0xbc01) == 0);
	assert(gemini_bootcount_decode(0xbc04) == 0);

	/*
	 * DOM=0 distinguishes every encoded count from every valid alarm day,
	 * independently of the hour and minute fields.
	 */
	for (dom = 1; dom <= 31; dom++)
		for (hour = 0; hour <= 23; hour++)
			for (min = 0; min <= 59; min++) {
				unsigned int raw = alarm_spar1(dom, hour, min);

				assert(gemini_bootcount_decode(raw) == 0);
			}

	puts("bootcount policy: all assertions passed");
	return 0;
}
