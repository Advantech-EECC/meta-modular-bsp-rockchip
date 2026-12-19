FILESEXTRAPATHS:prepend := "${THISDIR}/linux-yocto:${THISDIR}/linux-yocto/common:"

COMPATIBLE_MACHINE:rsb4810 = "rsb4810"
COMPATIBLE_MACHINE:aom5841 = "aom5841"

# Per-machine kernel settings live in recipes-kernel/linux/linux-yocto/<MACHINE>.inc.
# "include" (unlike "require") silently skips machines without such a file.
include recipes-kernel/linux/linux-yocto/${MACHINE}.inc
