// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2015 Google, Inc
 */

#include <dm.h>
#include <mmc.h>
#include <part.h>
#include <asm/test.h>
#include <dm/test.h>
#include <test/test.h>
#include <test/ut.h>

/*
 * Basic test of the mmc uclass. We could expand this by implementing an MMC
 * stack for sandbox, or at least implementing the basic operation.
 */
static int dm_test_mmc_base(struct unit_test_state *uts)
{
	struct udevice *dev;

	ut_assertok(uclass_get_device(UCLASS_MMC, 0, &dev));

	return 0;
}
DM_TEST(dm_test_mmc_base, UTF_SCAN_PDATA | UTF_SCAN_FDT);

static int dm_test_mmc_blk(struct unit_test_state *uts)
{
	struct udevice *dev;
	struct blk_desc *dev_desc;
	int i;
	char write[4 * 512], read[4 * 512];

	ut_assertok(uclass_get_device(UCLASS_MMC, 0, &dev));
	ut_assertok(blk_get_device_by_str("mmc", "0", &dev_desc));

	/* Write a few blocks and verify that we get the same data back */
	ut_asserteq(512, dev_desc->blksz);
	for (i = 0; i < sizeof(write); i++)
		write[i] = i;
	ut_asserteq(4, blk_dwrite(dev_desc, 0, 4, write));
	ut_asserteq(4, blk_dread(dev_desc, 0, 4, read));
	ut_asserteq_mem(write, read, sizeof(write));

	/* Now erase two of them [1 - 2] and verify all blocks */
	memset(&write[512], '\0', 2 * 512);
	ut_asserteq(2, blk_derase(dev_desc, 1, 2));
	ut_asserteq(4, blk_dread(dev_desc, 0, 4, read));
	ut_asserteq_mem(write, read, sizeof(write));

	return 0;
}
DM_TEST(dm_test_mmc_blk, UTF_SCAN_PDATA | UTF_SCAN_FDT);

/* A card may report an error and READY_FOR_DATA in the same R1 response. */
static int dm_test_mmc_status(struct unit_test_state *uts)
{
	struct blk_desc *desc;
	struct udevice *dev;
	char buf[1024] = {};
	int dat0;

	ut_assertok(blk_get_device_by_str("mmc", "0", &desc));
	dev = dev_get_parent(desc->bdev);
	ut_asserteq(512, desc->blksz);

	for (dat0 = 0; dat0 < 2; dat0++) {
		sandbox_mmc_set_status(dev, MMC_CMD_SEND_STATUS, dat0);
		ut_asserteq(0, blk_dwrite(desc, 0, 1, buf));
		ut_asserteq(1, blk_dwrite(desc, 0, 1, buf));

		sandbox_mmc_set_status(dev, MMC_CMD_SEND_STATUS, dat0);
		ut_asserteq(0, blk_derase(desc, 0, 1));
		ut_asserteq(1, blk_derase(desc, 0, 1));

		sandbox_mmc_set_status(dev, MMC_CMD_STOP_TRANSMISSION, dat0);
		ut_asserteq(0, blk_dwrite(desc, 0, 2, buf));
		ut_asserteq(2, blk_dwrite(desc, 0, 2, buf));
	}

	return 0;
}

DM_TEST(dm_test_mmc_status, UTF_SCAN_PDATA | UTF_SCAN_FDT);
