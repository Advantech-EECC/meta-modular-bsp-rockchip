FILESEXTRAPATHS:prepend := "${THISDIR}/u-boot:"

# Per-machine U-Boot settings live in recipes-bsp/u-boot/u-boot/<MACHINE>.inc.
# "include" (unlike "require") silently skips machines without such a file.
include recipes-bsp/u-boot/u-boot/${MACHINE}.inc
