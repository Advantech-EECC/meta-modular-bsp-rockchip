# RK3576 DDR init blob (TPL), not covered by upstream meta-rockchip yet.
# The rkbin revision pinned by meta-rockchip (rockchip-rkbin.inc) ships
# rk3576_ddr_lp4_2112MHz_lp5_2736MHz_v1.09.bin (LPDDR4/4X/5 in one blob).

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

COMPATIBLE_MACHINE:rk3576 = "rk3576"
RKBIN_BINDIR:rk3576 ?= "bin/rk35/"

RKBIN_BINVERS:rk3576 ?= "v1.09"
RKBIN_BINFILE:rk3576 ?= "rk3576_ddr_lp4_2112MHz_lp5_2736MHz_${RKBIN_BINVERS}.bin"
RKBIN_DEPLOY_FILENAME:rk3576 ?= "ddr-rk3576.bin"
DDRBIN_TOOL_SOC:rk3576 ?= "rk3576"

# AOM-5841: run the whole boot chain at 115200 like the RSB-4810 (the stock
# blob uses 1500000). ddrbin_param.txt (per machine, next to this file) only
# overrides "uart baudrate"; the DDR blob passes the console settings on to
# BL31 and U-Boot SPL.
RKBIN_DDR_RECONFIGURE:aom5841 = "1"
