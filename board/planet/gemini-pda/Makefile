# SPDX-License-Identifier: GPL-2.0

obj-y += gemini-pda.o
obj-$(CONFIG_FASTBOOT) += fastboot.o
obj-$(CONFIG_CMD_BOOTI) += boot_android.o
obj-$(CONFIG_GEMINI_CHAINLOAD) += chainload.o
# bootonce is stage-2 only (the chainload-disabled build): the inverse of the
# loop guard above. board/planet/gemini-pda/bootonce.c.
ifneq ($(CONFIG_GEMINI_CHAINLOAD),y)
obj-y += bootonce.o
endif
