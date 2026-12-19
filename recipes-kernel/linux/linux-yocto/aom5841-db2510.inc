# AOM-5841 module on the SOM-DB2510 carrier.
#   aom5841/        module devicetree include and kernel config
#   aom5841-db2510/ carrier devicetree

KERNEL_DTS_DIR = "arch/arm64/boot/dts/rockchip"

SRC_URI += " \
    file://rk3576-aom5841.dtsi;subdir=${KERNEL_DTS_DIR} \
    file://rk3576-aom5841-db2510.dts;subdir=${KERNEL_DTS_DIR} \
    file://aom5841.cfg \
"

do_configure:prepend() {
    cp "${UNPACKDIR}/${KERNEL_DTS_DIR}/rk3576-aom5841.dtsi" \
       "${UNPACKDIR}/${KERNEL_DTS_DIR}/rk3576-aom5841-db2510.dts" \
       "${S}/${KERNEL_DTS_DIR}/"
    grep -q 'rk3576-aom5841-db2510.dtb' "${S}/${KERNEL_DTS_DIR}/Makefile" || \
        echo 'dtb-$(CONFIG_ARCH_ROCKCHIP) += rk3576-aom5841-db2510.dtb' >> "${S}/${KERNEL_DTS_DIR}/Makefile"
}
