/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Pure RTC bootcount decoding shared by the Gemini board code and its host
 * test. 0x04nn has DOM=0, which no valid power-on alarm time can contain.
 */
#ifndef __GEMINI_BOOTCOUNT_POLICY_H
#define __GEMINI_BOOTCOUNT_POLICY_H

#define GEMINI_RTC_BOOTCOUNT_MAGIC	0x0400U
#define GEMINI_RTC_BOOTCOUNT_COUNT_MASK	0x00ffU

static inline unsigned int gemini_bootcount_encode(unsigned long count)
{
	if (count > GEMINI_RTC_BOOTCOUNT_COUNT_MASK)
		count = GEMINI_RTC_BOOTCOUNT_COUNT_MASK;

	return GEMINI_RTC_BOOTCOUNT_MAGIC | count;
}

static inline unsigned long gemini_bootcount_decode(unsigned int spar1)
{
	if ((spar1 & ~GEMINI_RTC_BOOTCOUNT_COUNT_MASK) !=
	    GEMINI_RTC_BOOTCOUNT_MAGIC)
		return 0;

	return spar1 & GEMINI_RTC_BOOTCOUNT_COUNT_MASK;
}

#endif /* __GEMINI_BOOTCOUNT_POLICY_H */
