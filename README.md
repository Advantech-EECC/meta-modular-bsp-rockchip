# Advantech BSP for Rockchip based boards

This reference BSP adds minimalistic changes to the upstream
[meta-rockchip](https://git.yoctoproject.org/meta-rockchip) layer to support
Advantech boards. Note that some boards may have only limited features with
this BSP. However, more features can be added in another layer on top of this
layer.

The following boards are supported by this layer:

Preliminary support:

* RSB-4810 (MACHINE=`rsb4810` Rockchip RK3568)
* AOM-5841 SMARC module on the SOM-DB2510 carrier (MACHINE=`aom5841-db2510`
  Rockchip RK3576; bring-up: console, eMMC, SD, Ethernet, USB)

## Dependencies

This layer depends on the following layers (all on the `wrynose` branch):

* [openembedded-core](https://git.openembedded.org/openembedded-core) (or poky)
* [meta-arm](https://git.yoctoproject.org/meta-arm) (`meta-arm` and `meta-arm-toolchain`)
* [meta-rockchip](https://git.yoctoproject.org/meta-rockchip)

## Building

Set up a build as usual for openembedded-core/poky, add the layers above and
this layer to `conf/bblayers.conf`, then:

```
MACHINE=rsb4810 bitbake core-image-minimal
```

Use `MACHINE=aom5841-db2510` for the AOM-5841 on the SOM-DB2510.

The resulting wic image can be written to an SD card or directly to the
eMMC. The DDR init blob (TPL), TF-A (BL31) and OP-TEE come prebuilt from the
`rockchip-rkbin-*` recipes provided by upstream meta-rockchip; no additional
firmware setup is needed. Upstream has no RK3576 support yet, so this layer
extends those recipes for the AOM-5841, which does not use OP-TEE.

## Bootable SD card image (wic)

Every image build produces a bootable disk image
`tmp/deploy/images/<machine>/<image>.rootfs.wic` (plus a `.wic.bmap`), using
the canonical Rockchip SD card layout from upstream meta-rockchip
(`rockchip.wks`): GPT partition table, `idbloader.img` (TPL+SPL) as raw
sectors at sector 64, U-Boot proper (`u-boot.itb`) at sector 16384 and the
ext4 root filesystem (partition label `rootfsA`) at sector 32768. There is
no FAT boot partition — the kernel fitImage lives in `/boot` of the root
filesystem, next to the U-Boot boot script (`boot.scr`, RSB-4810) or the
extlinux configuration (AOM-5841) that loads it.

The `rockchip.wks` layout is:

| Component | Location | Description |
| --- | --- | --- |
| Partition table | Disk start | GPT |
| `idbloader.img` | Raw sectors starting at 64 | TPL + SPL |
| `u-boot.itb` | Raw sectors starting at 16384 | U-Boot proper |
| Root filesystem | Partition starting at sector 32768 | ext4, labeled `rootfsA` |

Flash it to an SD card with bmaptool (fast, recommended):

```
bmaptool copy tmp/deploy/images/<machine>/<image>.rootfs.wic /dev/sdX
```

or with plain dd:

```
dd if=tmp/deploy/images/<machine>/<image>.rootfs.wic of=/dev/sdX bs=4M conv=fsync
```

Board-specific notes:

* **Boot order (RSB-4810):** the RK3568 BootROM probes SPI NOR, then eMMC, then SD.
  The board therefore boots from SD only while the eMMC bootloader area is
  empty — on a factory board the preinstalled Advantech firmware on eMMC
  wins. To force SD boot, erase the eMMC loader first (maskrom mode over
  USB OTG: `rkdeveloptool ef`), or replace the eMMC contents entirely —
  both covered in the [flashing guide](docs/flashing.md), including the
  J1 jumper configuration needed to enter maskrom mode.
* Once SPL (loaded from SD) runs, it continues from the SD card
  (`same-as-spl` boot order), so U-Boot, kernel and rootfs are all taken
  from the card.
* If both the SD card and the eMMC carry a `rootfsA` partition label,
  extlinux's `root=PARTLABEL=rootfsA` may resolve to the eMMC partition;
  prefer a blank/erased eMMC while validating SD boot. This applies to
  boards booting through extlinux (AOM-5841); the RSB-4810 boot script
  passes the root device explicitly.

## Flashing the eMMC over USB OTG

The wic image can be written directly to the on-board eMMC over the USB
OTG port with the open-source
[rkdeveloptool](https://github.com/rockchip-linux/rkdeveloptool). See the
dedicated **[board flashing guide](docs/flashing.md)** for how to enter
maskrom mode (jumper J1 on the RSB-4810, switch SW4 on the SOM-DB2510),
tool installation and the step-by-step procedure.

## Updating the RSB-4810 (update.img)

The build automatically produces a Rockchip `update.img`
(`tmp/deploy/images/rsb4810/<image>.update-img`) packing the miniloader
(`MiniLoaderAll.bin`, from rkbin via `boot_merger`), the partition map
(`parameter.txt`), U-Boot proper and the ext4 rootfs with `afptool` +
`rkImageMaker` — the same flow Advantech uses in its
[Debian BSP](https://docs.aim-linux.advantech.com/docs/bsp/rockchip/Debian/Debian11/RK3568/).
The partition offsets in `parameter.txt` match the wic layout, so an eMMC
flashed from `update.img` is identical to one flashed from the wic image.

Two ways to flash it:

* **SD upgrade card (Windows):** write `update.img` to a microSD card with
  SDDiskTool / SD_Firmware_Tool ("Upgrade Firmware" mode, per the
  [Advantech instructions](https://docs.aim-linux.advantech.com/docs/bsp/rockchip/General/Update-Image/SD-Card)),
  insert it into the powered-off board and power on. The miniloader flashes
  the eMMC and prints "Please remove SD CARD!!!" on the serial console;
  remove the card and the board reboots from eMMC.
* **USB OTG (Linux, scriptable):** put the board into maskrom mode (J1
  jumper or recovery button, see the [flashing guide](docs/flashing.md)),
  connect the OTG port and run `upgrade_tool uf update.img` (from rkbin
  `tools/`) or flash the wic image with `rkdeveloptool`.

## SD upgrade card (Linux, no SDDiskTool)

The build also produces a ready-made SD upgrade card image
(`tmp/deploy/images/rsb4810/<image>.sdupdate-img`), the Linux replacement
for the SDDiskTool step: write it to a microSD card with `dd` (the file is
sparse, so use `conv=sparse` only to another file — to a real card use):

```
dd if=tmp/deploy/images/rsb4810/<image>.sdupdate-img of=/dev/sdX bs=4M conv=fsync
```

The card is the normal bootable wic image plus an extra FAT32 partition
labelled `RK_UPDATE` holding `sd_boot_config.config` (`fw_update=1`) and a
copy of the wic image as flash payload. When the board boots from the
card, the `rockchip-sd-installer` service (installed in every image for
this machine) detects the upgrade volume, writes the payload to the eMMC,
clears the `fw_update` flag, prints `Please remove SD CARD!!!` on the
console and reboots — after which the board boots the new firmware from
eMMC, exactly like the vendor upgrade flow.

Notes:

* **Triggering SD boot:** the RK3568 BootROM prefers the eMMC. On a board
  with a working eMMC loader, erase it once (loader/maskrom mode over USB
  OTG: `rkdeveloptool db MiniLoaderAll.bin` then `rkdeveloptool ef`, or
  `upgrade_tool ef`) or hold the recovery
  button so the BootROM falls through to the SD card. A board with a
  blank/bricked eMMC boots the upgrade card directly.
* The vendor SDDiskTool card format itself (RC4-encoded legacy IDBlock at
  sector 64 + vendor recovery ramdisk) is not used: RK356x BootROMs
  consume the newer unencrypted NEWIDB loader format and this BSP's
  mainline U-Boot has no vendor recovery handoff. The wic-based card
  boots through the standard idbloader/U-Boot/extlinux path instead.
* The flag is cleared after flashing, so rebooting with the card still
  inserted does not flash twice; the card can be re-armed by setting
  `fw_update=1` in `sd_boot_config.config` again.

The three build artifacts at a glance:

| Artifact          | Use                                                        |
| ----------------- | ---------------------------------------------------------- |
| `<image>.wic`     | direct dd to SD/eMMC; SD boot needs empty eMMC loader      |
| `<image>.update-img` | `upgrade_tool uf` / `rkdeveloptool` over USB OTG, or Windows SDDiskTool input |
| `<image>.sdupdate-img` | dd to SD card → boots and self-flashes the eMMC       |

## RSB-4810

3.5" SBC based on the Rockchip RK3568 (quad Cortex-A53/A55 class, Cortex-A55),
using the mainline-based `linux-yocto` kernel and mainline U-Boot
(`evb-rk3568_defconfig` with the RSB-4810 devicetree).

Serial console: **115200;ttyS2** (debug UART). The whole stack runs at
115200 instead of the Rockchip-default 1.5 MBd, because many USB-UART
adapters (classic CP2102, older PL2303) cannot generate an accurate
1500000 baud:

* miniloader DDR blob — `RKBIN_UART_BAUDRATE` in `conf/machine/rsb4810.conf`,
  applied with rkbin's `ddrbin_tool` (rockchip-rkbin-loader recipe);
* U-Boot — `baudrate-115200.cfg` fragment (`CONFIG_BAUDRATE=115200`) in
  `recipes-bsp/u-boot/u-boot/rsb4810.inc`;
* getty — `SERIAL_CONSOLES = "115200;ttyS2"` in the machine configuration;
* kernel `console=` — set in the boot script,
  `recipes-bsp/boot-script/boot-script/rsb4810/boot.cmd`;
* devicetree `stdout-path = "serial2:115200n8"` (earlycon) in both the
  kernel and U-Boot copies of `rk3568-rsb4810.dts`.

To return to the stock 1500000 rate, revert all these spots together —
a mixed-rate stack means garbage from whichever stage disagrees with the
terminal.

The systemd `osc-context` feature (systemd ≥ 257,
`/etc/profile.d/80-systemd-osc-context.sh`) is disabled for this machine
(`recipes-core/systemd/systemd_%.bbappend`): it makes bash wrap every
prompt/command in OSC 3008 escape sequences
(`3008;start=…;machineid=…;bootid=…`) that minicom/picocom print as
literal garbage on the serial console.

| Device    | Status | Comment                                     |
| --------- | ------ | ------------------------------------------- |
| eMMC      | ✅     | Boots flashed wic image |
| SD Card   | ✅     | Boots wic image (needs empty eMMC loader) |
| ETH0      | ✅     | 1Gbps (GMAC0, RTL8211F PHY); driver built-in |
| ETH1      | ✅     | 1Gbps (GMAC1, RTL8211F PHY); driver built-in |
| USB 2.0   | ✅     | Tested |
| USB 3.0   | ⚠️     | Re-test |
| HDMI      | ✅     | Tested |
| LVDS      | ⚠️     | LVDS0 via out-of-tree patches + `lvds` overlay, not tested (see [LVDS panel](#rsb-4810-lvds-panel)) |
| eDP       | ❌     | Needs porting from the vendor kernel        |
| PCIe/M.2  | ⚠️     | Not tested |
| Mini-PCIe | ⚠️     | Not tested |
| UART      | ✅     | Debug console on ttyS2 @ 115200 |
| I2C       | ⚠️     | Not tested |
| CAN       | ❌     | Not tested |
| RTC       | ❌     | Not tested | 
| Watchdog  | ⚠️     | Not tested |
| Wi-Fi/BT  | ❌     | M.2 module (Not tested) |

Legend: ✅ working, ⚠️ untested/partial, ❌ not yet supported.

### RSB-4810 LVDS panel

The RK3568 LVDS transmitter is not supported by mainline Linux. This layer
carries the series "drm/rockchip: add RK3568 LVDS support" by Rok Markovic
([lore](https://lore.kernel.org/all/20260724080824.115260-1-rok@kanardia.eu/),
submitted upstream) as
`recipes-kernel/linux/linux-yocto/rsb4810/000[1-4]-*.patch`, plus the
`rsb4810-lvds.cfg` kernel config fragment and the devicetree overlay
`rk3568-rsb4810-lvds.dtso`. Limitations: single-channel LVDS0 only,
driven by VOP2 video port 1 (vp0 drives HDMI, vp2 has a known bug).

The overlay is set up for the Advantech IDK-1107WR-40WVA1E kit (AUO
G070VW01 V0, 7" 800x480, listed as `lvds-g070vw01` in Advantech's
RSB-4810 BSP). The timings come from Advantech's Rockchip vendor kernel:
33.3 MHz, htotal 1056, vtotal 508 (~62 Hz), DE mode, `vesa-24`.

The panel control lines (schematic sheets 12/26) are listed below. The
schematic net names end in `_GPIO3_C6`/`_GPIO3_C7`; these are stale labels
from the Rockchip reference template. GPIO3_C6..D3 carry SDMMC2 for the
M.2 SDIO Wi-Fi, and the LVDS overlay does not touch them.

| Net            | Pin      | Function                                              |
| -------------- | -------- | ----------------------------------------------------- |
| `LCD_EN_H`     | GPIO3_D4 | panel VDD load switch (`VDD_LVDS`), `vdd_lvds` regulator |
| `LCD_RST_L`    | GPIO3_D5 | 12 V backlight power (`+VDD_BKLT`, Q87/Q86), `vdd_bklt` regulator; not a panel reset |
| `LVDS_BLENH`   | GPIO0_A0 | backlight enable, `BL` pin 3                          |
| `LCD0_BL_PWM4` | PWM4     | backlight dimming, `BL` pin 4                         |

**Enabling the overlay.** `rk3568-rsb4810-lvds.dtbo` is built with the
kernel, deployed next to the DTB and packed into the fitImage. The boot
script applies the overlays listed in the U-Boot variable `overlays`.
The variable is unset by default, so HDMI-only setups are unaffected. At
the U-Boot prompt:

```
setenv overlays lvds
saveenv
boot
```

The U-Boot environment is stored on the MMC device the board booted from
(`saveenv.cfg`), so the setting persists across reboots. The boot log then shows `Applied
devicetree overlay rk3568-rsb4810-lvds.dtbo`. If extracting or applying
an overlay fails, an error is printed and the board boots with the plain
devicetree. Use `setenv overlays; saveenv` to disable it again.

**Jumpers.** The panel and backlight supply voltages are selected by
jumpers only; there is no software control (see the
[Advantech jumper list](https://docs.aim-linux.advantech.com/docs/processors/rockchip/RK3568/RSB-4810_wiki_data/RSB-4810_Debian11_User_Guide)).
Set them to match the panel before connecting it:

| Jumper | Function                       | Settings                       | IDK-1107WR (G070VW01) |
| ------ | ------------------------------ | ------------------------------ | --------------------- |
| `VDD2` | LVDS panel VDD (`VDD_LVDS`)    | 1-2: 3.3 V (default), 2-3: 5 V | 1-2 (3.3 V)           |
| `BLP1` | LVDS backlight power, 3.3/5 V  | 1-2: 5 V (default), 2-3: 3.3 V | removed               |
| `BLP2` | LVDS backlight power, 12 V     | 1-2: 12 V                      | fitted (12 V)         |

The backlight cable goes to the 5-pin `BL` connector (pin 1 `+VDD_BKLT`,
2 GND, 3 `LVDS_BLEN`, 4 `LVDS_PWM`, 5 +5 V). The LVDS pairs go to the
40-pin `LVDS` connector.

**Testing.** `modetest` (from `libdrm-tests`), `gpioset`/`gpioget`
(from `libgpiod-tools`, only with meta-oe) and `kmscube` come with
`packagegroup-advantech-display-test`. It is included in core-image-base
and larger images (see `conf/machine/rsb4810.conf`); for
core-image-minimal add it via `CORE_IMAGE_EXTRA_INSTALL`.

```sh
dmesg | grep -iE 'lvds|vop2|dsidphy|panel'
cat /sys/class/drm/card*-LVDS-1/status
modetest -M rockchip -c
modetest -M rockchip -s <conn_id>@<crtc_id>:800x480 -v
echo 255 > /sys/class/backlight/backlight-lvds/brightness
```

Take `<conn_id>` from the LVDS connector line of `modetest -M rockchip
-c` and `<crtc_id>` from the CRTC belonging to VOP2 vp1 (`modetest -M
rockchip -p`).

The G070VW01 dimming input is analog (0.3-5 V), so the brightness may not
track the PWM duty cycle. The overlay defaults to full brightness (255).

**Troubleshooting.**

* *Backlight on, screen black:* check that the LVDS encoder is fed by
  VOP2 **vp1** (`&vp1` endpoint in the overlay, and the CRTC used in
  `modetest`). Then check `data-mapping`: `vesa-24` by default, `jeida-18`
  if the panel's SEL68 pin is strapped low. A wrong mapping usually gives
  a black or garbled picture. If the panel does not lock, try the
  alternative 29.5 MHz timing noted in the overlay. Also measure
  `VDD_LVDS` on the 40-pin connector (pins 1/2/5/6/40); it must be 3.3 V
  while GPIO3_D4 is high.
* *Backlight off:* check the jumpers, then test the lines independently
  with the overlay disabled (`setenv overlays; saveenv`). `gpioset -z`
  holds a line in the background until `pkill gpioset`:

  ```sh
  gpioset -z -c gpiochip3 29=1   # GPIO3_D5: +VDD_BKLT (BL pin 1) -> 12 V
  gpioset -z -c gpiochip0 0=1    # GPIO0_A0: LVDS_BLEN (BL pin 3)
  ```

  Test PWM4 through `/sys/class/pwm`: export channel 0, then set `period`
  25000, `duty_cycle` and `enable` 1.

## AOM-5841 on SOM-DB2510

SMARC 2.x module based on the Rockchip RK3576 (4x Cortex-A72 + 4x
Cortex-A53) on the SOM-DB2510 carrier board, using the mainline-based
`linux-yocto` kernel and mainline U-Boot (`generic-rk3576_defconfig`).
U-Boot uses its generic RK3576 devicetree; the board devicetree is packed
into the kernel fitImage.

Support is at an early bring-up stage. The build produces the wic image
and `MiniLoaderAll.bin`, but no `update.img` yet.

To flash the eMMC over USB, enter maskrom mode with switch **SW4** on the
SOM-DB2510: position 5 ON, all others OFF. Set all positions back to OFF
for normal boot. See the [flashing guide](docs/flashing.md#aom-5841-on-som-db2510).

Serial console: **115200;ttyS0** (UART0). On the SOM-DB2510 it is
available as **RS-232 only**, on the shared COM2/COM4 header; do not
connect a TTL-level USB-UART adapter. The
[Advantech user guide](https://docs.aim-linux.advantech.com/docs/processors/rockchip/RK3576/AOM-5841_wiki_data/AOM-5841_Debian12_User_Guide)
lists COM4 as the debug port; if it stays silent, try COM2. As on the
RSB-4810, the whole boot chain runs at 115200:

* DDR init blob — `ddrbin_param.txt` in
  `recipes-bsp/rkbin/rockchip-rkbin-ddr/aom5841/`;
* miniloader DDR blob — `RKBIN_UART_BAUDRATE` in
  `conf/machine/aom5841-db2510.conf`;
* U-Boot — `baudrate-115200.cfg` fragment in
  `recipes-bsp/u-boot/u-boot/aom5841-db2510/`;
* kernel `console=`/getty — `SERIAL_CONSOLES = "115200;ttyS0"`;
* devicetree `stdout-path = "serial0:115200n8"` in
  `rk3576-aom5841-db2510.dts`.

| Device     | Status | Comment                                     |
| ---------- | ------ | ------------------------------------------- |
| eMMC       | ✅     | Boots flashed wic image |
| SD Card    | ⚠️     | Enabled up to high-speed mode (no UHS), boot not tested |
| ETH0       | ⚠️     | 1Gbps (GMAC0, YT8531SC PHY); driver built-in, throughput not tested |
| ETH1       | ⚠️     | 1Gbps (GMAC1, YT8531SC PHY); driver built-in, throughput not tested |
| USB 2.0    | ⚠️     | Type-A and micro-AB ports, host mode only, not tested |
| USB 3.0    | ⚠️     | SuperSpeed on the Type-C connector, host mode only, not tested |
| UART       | ✅     | Debug console on ttyS0 @ 115200; other ports not enabled yet |
| I2C        | ⚠️     | Only the module's PMIC bus (i2c-1); carrier devices not enabled yet |
| Watchdog   | ⚠️     | Internal watchdog, not tested |
| HDMI/DP    | ❌     | Not enabled yet |
| LVDS/DSI   | ❌     | Not enabled yet |
| PCIe/M.2   | ❌     | Not enabled yet |
| Mini-PCIe  | ❌     | Not enabled yet |
| CAN        | ❌     | Not enabled yet |
| Audio      | ❌     | Not enabled yet |
| RTC        | ❌     | Not enabled yet |

Legend: ✅ working, ⚠️ untested/partial, ❌ not yet supported.

The machine configuration sets the `aom5841` override for everything that
belongs to the module, so that other carrier boards can reuse the module
devicetree (`rk3576-aom5841.dtsi`), kernel fragment and rkbin settings.

## Layer structure

```
classes/rockchip-update-img.bbclass    Rockchip update.img image type (eMMC upgrade)
classes/rockchip-sdupdate-img.bbclass  SD upgrade card image type (wic + RK_UPDATE volume)
conf/machine/rsb4810.conf              machine configuration (thin, on top of
                                       meta-rockchip's conf/machine/include/rk3568.inc)
conf/machine/aom5841-db2510.conf       machine configuration (module + carrier)
conf/machine/include/rk3576.inc        RK3576 SoC include (not in meta-rockchip yet)
docs/flashing.md                       board flashing guide (rkdeveloptool, maskrom mode)
recipes-bsp/boot-script/               U-Boot boot script (RSB-4810)
recipes-bsp/rkbin/                     Rockchip miniloader (MiniLoaderAll.bin via boot_merger),
                                       RK3576 DDR init and TF-A blobs
recipes-bsp/rockchip-pack-tools/       native afptool/rkImageMaker packaging tools
recipes-bsp/rockchip-sd-installer/     boot service flashing the eMMC from an SD upgrade card
recipes-bsp/u-boot/                    U-Boot board integration (per-machine .inc + files)
recipes-graphics/packagegroups/        display test tools (modetest, kmscube)
recipes-kernel/linux/                  kernel board integration:
  linux-yocto/<machine>.inc            per-machine devicetree/config wiring
  linux-yocto/<machine>/               board devicetree sources, overlays, patches
  linux-yocto/aom5841/                 AOM-5841 module devicetree and kernel config
  linux-yocto/common/                  shared kernel config fragments
```
