// SPDX-License-Identifier: GPL-2.0
/*
 * Remote-safe "boot once" for the Planet Gemini PDA (MediaTek MT6797).
 *
 * Stage-2 only (built with CONFIG_GEMINI_CHAINLOAD disabled; see the Makefile).
 * Lets a test kernel be tried over Wi-Fi with no USB and fall back to the
 * DEFAULT extlinux kernel (next41) on any hang, with no physical interaction.
 *
 * On a healthy two-stage boot the RTC bootcount (gemini-pda.c, MT6351 RTC
 * RTC_SPAR1) climbs stage 1 (+1, in gemini_chainload before booti) then stage 2
 * (+1, in autoboot main_loop) and is cleared by Linux on reaching userspace.
 * board_late_init() - where this runs - is before stage 2's own increment, so a
 * fresh first attempt is seen here as bootcount <= 1 (stage 1's increment only);
 * a value > 1 means a previous stage-2 attempt already ran main_loop, hung, and
 * the SoC reset, i.e. this is a retry. That split is the robust "first attempt"
 * test and needs no extra RTC register (RTC_SPAR1 is already the bootcount and
 * RTC_SPAR0's freedom on this unit is unverified).
 *
 * Decision (file = /boot/bootonce on the "linux" ext4 partition, a single
 * extlinux LABEL):
 *   - absent:            do nothing, normal boot.
 *   - present, bc <= 1:  FIRST attempt. Set env pxe_label_override to the label
 *                        so extlinux/bootflow boots it, set gemini_bootonce so
 *                        ft_board_setup() adds "bootonce panic=10" to the kernel
 *                        command line (early panic -> reset -> fall back), and
 *                        arm the TOPRGU watchdog to ~30 s so a hang before the
 *                        kernel/health service takes the WDT over still resets.
 *   - present, bc > 1:   RETRY (the previous bootonce attempt failed). Ignore
 *                        the label so the extlinux DEFAULT (next41) boots, and
 *                        reset the bootcount to 0 so stage 2's own increment
 *                        cannot push it past "bootlimit" into altbootcmd
 *                        (fastboot usb 0) - a strand with no USB. The known-good
 *                        default is always preferred over the fastboot fallback
 *                        while a bootonce is in flight; once any boot reaches
 *                        userspace Linux removes /boot/bootonce (the health
 *                        service on a bootonce boot, the bootcount-clear drop-in
 *                        on a default boot) and normal bootcount behaviour
 *                        resumes.
 *
 * U-Boot has ext4 READ only, so it cannot remove /boot/bootonce; the Linux side
 * owns the one-shot consume (flash-work/bootonce/).
 */

#include <blk.h>
#include <bootcount.h>
#include <dm.h>
#include <env.h>
#include <fs.h>
#include <mapmem.h>
#include <part.h>
#include <wdt.h>
#include <asm/io.h>
#include <linux/string.h>
#include "bootonce_policy.h"

#define BOOTONCE_PART	"linux"
#define BOOTONCE_FILE	"/boot/bootonce"
#define BOOTONCE_MAX	128		/* label file is a single short line */
#define BOOTONCE_SCRATCH 0x58000000	/* fastboot download buffer, free here */

/* TOPRGU watchdog raw registers (mtk_wdt.c), reached via the WDT udevice base.
 * The U-Boot driver clamps wdt_start() to ~16 s (mtk_wdt_set_timeout), but the
 * hardware LENGTH field goes further: ~30 s is proven by flash-work/dbg/
 * oneshot.sh writing 0xf008. Stage 1 already armed the RGU through the driver
 * (mode EN | AUTO_RESTART | EXTEN) before booti, so extending LENGTH and kicking
 * RESTART here just stretches that same armed watchdog to ~30 s. */
#define MTK_WDT_LENGTH		0x04
#define MTK_WDT_RESTART		0x08
#define WDT_LENGTH_30S		((1920 << 5) | 0x8)	/* 1920 * 15.625 ms = 30 s */
#define WDT_RESTART_KEY		0x1971

/*
 * Read the label from /boot/bootonce into out[] (NUL-terminated), returning its
 * length or < 0 on any error (absent/empty file, or no label-safe prefix). The
 * charset validation lives in bootonce_parse_label() (bootonce_policy.h).
 */
static int bootonce_read_label(char *out, int outsz)
{
	struct disk_partition info;
	struct blk_desc *desc;
	loff_t sz = 0, rd = 0;
	int idx;

	desc = blk_get_devnum_by_uclass_id(UCLASS_MMC, 0);
	if (!desc)
		return -1;
	idx = part_get_info_by_name(desc, BOOTONCE_PART, &info);
	if (idx < 0)
		return -1;

	if (fs_set_blk_dev_with_part(desc, idx))
		return -1;
	if (fs_size(BOOTONCE_FILE, &sz) || sz == 0 || sz > BOOTONCE_MAX)
		return -1;

	if (fs_set_blk_dev_with_part(desc, idx))
		return -1;
	if (fs_read(BOOTONCE_FILE, BOOTONCE_SCRATCH, 0, sz, &rd) || rd != sz)
		return -1;

	return bootonce_parse_label(map_sysmem(BOOTONCE_SCRATCH, sz), (int)sz,
				    out, outsz);
}

/* Extend the stage-1-armed TOPRGU watchdog to ~30 s (see the macros above). */
static void bootonce_arm_wdt(void)
{
	struct udevice *wdt;
	void __iomem *base;

	if (uclass_first_device_err(UCLASS_WDT, &wdt)) {
		printf("bootonce: no WDT device, arming skipped\n");
		return;
	}
	/* Re-arm through the driver first so the mode bits are certainly set
	 * (EN | AUTO_RESTART | EXTEN), then stretch LENGTH past the driver's
	 * ~16 s clamp to ~30 s and reload the counter. */
	wdt_start(wdt, 15000, 0);
	base = dev_read_addr_ptr(wdt);
	if (!base) {
		printf("bootonce: WDT base unknown, left at the driver ~16 s\n");
		return;
	}
	writel(WDT_LENGTH_30S, base + MTK_WDT_LENGTH);
	writel(WDT_RESTART_KEY, base + MTK_WDT_RESTART);
	printf("bootonce: TOPRGU armed ~30 s\n");
}

void gemini_bootonce(void)
{
	char label[64];
	int have_label;

	have_label = bootonce_read_label(label, sizeof(label)) >= 0;

	switch (bootonce_decide(have_label, bootcount_load())) {
	case BOOTONCE_FIRST:
		/* First attempt: boot the requested label under a ~30 s guard. */
		env_set("pxe_label_override", label);
		env_set("gemini_bootonce", "1");
		bootonce_arm_wdt();
		printf("bootonce: first attempt, booting label '%s'\n", label);
		break;
	case BOOTONCE_RETRY:
		/* Retry after a failed bootonce: do not override, so the extlinux
		 * DEFAULT (next41) boots. The count is left to climb normally; the
		 * stage-2 altbootcmd (gemini-pda.c) boots the DEFAULT with the
		 * watchdog armed - never a fastboot strand - once the limit is hit,
		 * and a DEFAULT boot that reaches userspace clears it. */
		printf("bootonce: retry after failure, booting default (next41)\n");
		break;
	case BOOTONCE_NONE:
		break;			/* no request: normal boot */
	}
}
