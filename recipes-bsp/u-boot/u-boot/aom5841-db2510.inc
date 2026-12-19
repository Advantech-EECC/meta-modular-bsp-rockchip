# The AOM-5841 module boots with the generic RK3576 U-Boot
# (UBOOT_MACHINE = generic-rk3576_defconfig in the machine config): its
# minimal devicetree (arch/arm/dts/rk3576-generic.dts) already matches the
# module, with the debug console on UART0 (uart0m0), the eMMC on sdhci and
# the carrier SD card on sdmmc (card power is the native SDMMC0_PWREN pin).
# U-Boot only loads the kernel fitImage via extlinux; the fitImage carries
# the real board devicetree, so no board devicetree is needed in U-Boot yet.

SRC_URI += " \
    file://baudrate-115200.cfg \
"
