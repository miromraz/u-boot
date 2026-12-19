.. SPDX-License-Identifier: GPL-2.0+

Samsung Galaxy A52 4G (a52q)
============================

The Samsung Galaxy A52 4G (codename ``a52q``) is a smartphone based on the
Qualcomm SM7125 (a binned SM7150 / SC7180 derivative). U-Boot runs as a
chainloaded second-stage bootloader, launched by Samsung's stock ABL from the
Android ``boot`` partition.

See :doc:`phones` for general information about running U-Boot on Qualcomm
smartphones.

Building
--------

U-Boot uses the shared ``qcom_defconfig`` together with the phone and the
per-device config fragments::

  $ export CROSS_COMPILE=aarch64-linux-gnu-
  $ make O=.output qcom_defconfig qcom-phone.config a52q.config
  $ make O=.output -j$(nproc)

This produces ``u-boot-nodtb.bin`` and the control devicetree
``dts/upstream/src/arm64/qcom/sm7125-samsung-a52q.dtb`` in the output directory.

.. note::

   The SM7125 clock, pinctrl and UFS PHY support and the
   ``sm7125-samsung-a52q`` devicetree are prerequisites. The devicetree is
   provided by devicetree-rebasing (synced from Linux); until it lands there it
   must be added to ``dts/upstream/src/arm64/qcom/`` manually.

Packaging
---------

ABL expects an Android boot image (header version 0). U-Boot is chainloaded as
an arm64 ``Image``: ABL honours the image header's text offset, so
``a52q.config`` sets ``CONFIG_TEXT_BASE=0x80080000`` to advertise the required
``0x80000`` offset.

Qualcomm's ABL selects and appends the control DTB by matching its
``qcom,msm-id`` (``<0x1bb 0>``) and ``qcom,board-id`` (``<0x22 6>``). Pack the
gzipped U-Boot binary with the DTB appended (Image.gz-dtb style)::

  $ gzip -9 -n -c u-boot-nodtb.bin > kpayload.bin
  $ cat sm7125-samsung-a52q.dtb >> kpayload.bin
  $ echo | cpio -o -H newc | gzip -9 -n > ramdisk.gz
  $ mkbootimg --kernel kpayload.bin --ramdisk ramdisk.gz \
        --base 0x0 --kernel_offset 0x8000 --ramdisk_offset 0x2000000 \
        --second_offset 0x0 --tags_offset 0x1e00000 \
        --pagesize 4096 --header_version 0 -o boot.img

ABL also probes a DTBO partition. It must be given a DTBO image with an
*invalid* magic so ABL skips overlays and boots the appended DTB alone; a valid
empty DTBO header makes ABL fail and drop to Download Mode::

  $ head -c 4096 /dev/zero > dtbo.img

Flashing
--------

Flashing is done from Samsung's Download Mode with `odin4`_ (the stock ABL
fastboot is non-functional). Bundle ``boot.img`` and ``dtbo.img`` into an
Odin AP tar and flash both partitions::

  $ tar -H ustar -cf AP-uboot-a52q.tar boot.img dtbo.img
  $ odin4 -b AP-uboot-a52q.tar

Enter Download Mode by holding Volume Down + Volume Up while connecting USB.
Connect the phone directly to a USB port (not through a hub) for reliable
flashing.

.. warning::

   U-Boot arms the Qualcomm watchdog (``CONFIG_WDT_QCOM`` +
   ``CONFIG_WATCHDOG_AUTOSTART``, 30 s timeout) so a hung boot recovers to
   Download Mode. The booted OS **must** pet it: the mainline kernel does so via
   ``drivers/watchdog/qcom-wdt.c``. A kernel without that driver will be reset
   after 30 s.

Usage
-----

On boot a menu is shown for five seconds with two OS entries: *Linux* (booted
via the EFI bootmgr from the ``linux`` partition) and *LineageOS* (installed in
the ``recovery`` partition). Hold Volume Down during boot to force the menu.

.. _odin4: https://github.com/Adrilaw/Odinv4
