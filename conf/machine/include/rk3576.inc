# Rockchip RK3576 SoC support.
#
# Upstream meta-rockchip (wrynose) has no RK3576 machine include yet; this
# mirrors its rk3568.inc / rk3588s.inc. RK3576: 4x Cortex-A72 + 4x Cortex-A53.
# Drop this file once meta-rockchip gains an equivalent rk3576.inc.

SOC_FAMILY = "rk3576"

DEFAULTTUNE ?= "cortexa72-cortexa53-crypto"

ROCKCHIP_CLOSED_TPL ?= "1"

require conf/machine/include/soc-family.inc
require conf/machine/include/rockchip-defaults.inc
require conf/machine/include/arm/armv8a/tune-cortexa72-cortexa53.inc
require conf/machine/include/rockchip-wic.inc

KBUILD_DEFCONFIG ?= "defconfig"

# DDR init (TPL) and BL31 come prebuilt from rkbin (see the
# recipes-bsp/rkbin/*.bbappend files in this layer); OP-TEE is not used.
PREFERRED_PROVIDER_trusted-firmware-a = "rockchip-rkbin-tf-a"

UBOOT_SUFFIX ?= "itb"
UBOOT_ENTRYPOINT ?= "0x40200000"

TFA_PLATFORM = "rk3576"
TFA_BUILD_TARGET = "bl31"

# Deploy the miniloader (MiniLoaderAll.bin) next to the images, for
# rkdeveloptool db in maskrom mode. On the RSB-4810 the update-img image
# type pulls it in; RK3576 machines do not build an update.img yet.
EXTRA_IMAGEDEPENDS += "rockchip-rkbin-loader"

ENABLE_STATELESS_VPU_GST ?= "1"
