/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Pure "boot once" policy, with no U-Boot or libc dependencies, so it can be
 * unit-tested on the host (flash-work/bootonce/test-decide.c) and reused by
 * board/planet/gemini-pda/bootonce.c. See flash-work/bootonce/README.md.
 */
#ifndef __GEMINI_BOOTONCE_POLICY_H
#define __GEMINI_BOOTONCE_POLICY_H

enum bootonce_action {
	BOOTONCE_NONE = 0,	/* no (valid) request: normal boot */
	BOOTONCE_FIRST,		/* first attempt: boot the label under the WDT */
	BOOTONCE_RETRY,		/* retry after a failure: boot the default */
};

static inline int bootonce_label_char(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
	       (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
}

/*
 * Copy the leading label-safe run of src[0..n) into out (NUL-terminated); the
 * run stops at the trailing newline or any non-label byte, so junk never reaches
 * the environment. Returns the label length, or -1 if it is empty.
 */
static inline int bootonce_parse_label(const char *src, int n,
				       char *out, int outsz)
{
	int i;

	for (i = 0; i < n && i < outsz - 1; i++) {
		if (!bootonce_label_char(src[i]))
			break;
		out[i] = src[i];
	}
	out[i] = '\0';
	return i ? i : -1;
}

/*
 * Decide from "a valid label is present" and the bootcount seen in stage-2
 * board_late_init - which runs before stage 2's own main_loop increment. A fresh
 * first attempt is bc <= 1 (only stage 1 incremented, in gemini_chainload); a
 * value > 1 means a previous stage-2 attempt already ran main_loop, hung and
 * reset, i.e. this is a retry.
 */
static inline enum bootonce_action bootonce_decide(int have_label,
						   unsigned long bc)
{
	if (!have_label)
		return BOOTONCE_NONE;
	return bc <= 1 ? BOOTONCE_FIRST : BOOTONCE_RETRY;
}

/*
 * Every two-stage boot increments the bootcount twice (stage 1 in chainload.c
 * before booti, stage 2 in autoboot's main_loop), so with bootlimit=3 a single
 * hang of even the DEFAULT kernel would reach altbootcmd. Stage 2 is frozen-
 * stage-1's only caller, so it pre-decrements in board_late_init to cancel its
 * own upcoming increment: one two-stage boot then nets +1. Returns the value
 * stage 2 should store given the bootcount it sees (stage 1's increment).
 */
static inline unsigned long bootonce_fixup_count(unsigned long bc)
{
	return bc ? bc - 1 : 0;
}

#endif /* __GEMINI_BOOTONCE_POLICY_H */
