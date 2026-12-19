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

.. warning::

   This profile is a build candidate. It assumes an existing dedicated
   ``linux`` partition with a nested GPT and a separate recovery installation.
   The Android boot image and DTBO combination has not been validated with
   this revision. Do not flash these build outputs.

   The two SM7125 Samsung device trees are carried locally until available
   through the Linux devicetree sync. The SC7180 clock, pinctrl and UFS PHY
   drivers come from U-Boot.

   The profile enables the Qualcomm watchdog. The kernel must take over
   before its timeout. Verify recovery separately before any boot test.

Usage
-----

On boot a menu is shown for five seconds with two OS entries: *Linux* (booted
via the EFI bootmgr from the ``linux`` partition) and *LineageOS* (installed in
the ``recovery`` partition). Hold Volume Down during boot to force the menu.
