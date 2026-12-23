# Flashing boards over USB OTG (rkdeveloptool)

This guide describes how to flash images built by this layer to the
RSB-4810's eMMC over the USB OTG port using the open-source
[rkdeveloptool](https://github.com/rockchip-linux/rkdeveloptool).
The AOM-5841 on the SOM-DB2510 uses the same tools; see
[its section](#aom-5841-on-som-db2510) for the differences.
For SD card images and the Windows `update.img` flow, see the
[README](../README.md).

## Prerequisites

* A Linux host with a free USB port.
* A USB cable connected to the board's **USB OTG** port.
* (Recommended) serial console on the debug UART, **115200 8N1**
  (see the README for details).
* Build artifacts from `tmp/deploy/images/rsb4810/`:
  * `MiniLoaderAll.bin` — miniloader, deployed by the
    `rockchip-rkbin-loader` recipe;
  * `<image>.rootfs.wic` — bootable disk image;
  * optionally `<image>.update-img` — Rockchip `update.img`
    (for `upgrade_tool uf`, not needed for the rkdeveloptool flow below).

### Installing rkdeveloptool

Some distributions package it (`apt install rkdeveloptool` on recent
Debian/Ubuntu). To build from source:

```
git clone https://github.com/rockchip-linux/rkdeveloptool
cd rkdeveloptool
autoreconf -i && ./configure && make
sudo cp rkdeveloptool /usr/local/bin/
```

Dependencies: `libusb-1.0-0-dev`, `autoconf`, `automake`, `libtool`,
`pkg-config`.

Run it as root, or add a udev rule for the Rockchip USB VID `2207`.

## Jumper configuration (entering MASKROM mode)

Per the Advantech
[RSB-4810 Android 12 User Guide](https://docs.aim-linux.advantech.com/docs/processors/rockchip/RK3568/RSB-4810_wiki_data/RSB-4810_Android12_User_Guide),
MASKROM (recovery) mode is selected with jumper **J1**:

| J1 position | Mode |
| --- | --- |
| **2-3** (default) | Normal boot (SPI NOR → eMMC → SD) |
| **1-2** | MASKROM mode — BootROM waits on USB OTG |

Procedure:

1. Power off the board.
2. Move the **J1** jumper to short **pins 1-2**.
3. Connect the USB OTG port to the host and power on the board.
4. Verify the host sees the device:

   ```
   $ rkdeveloptool ld
   DevNo=1 Vid=0x2207,Pid=0x350a,LocationID=... Maskrom
   ```

5. **Move J1 back to pins 2-3 (default)** before flashing, so the board
   boots normally from eMMC afterwards. The board stays in MASKROM mode
   until the next power cycle.

Alternative without touching the jumper: hold the recovery button during
power-on (loader mode), or interrupt U-Boot on the serial console and run
`rbrom` to reboot into MASKROM.

## Flashing

In MASKROM mode only the BootROM answers on USB and it has no flash
driver: every flash command (`ef`, `ppt`, `td`, `wl`, ...) fails with
"Getting flash info from device failed!" until a loader is downloaded
into RAM first.

1. Download the miniloader into RAM:

   ```
   rkdeveloptool db MiniLoaderAll.bin
   ```

   Note: on RK356x the loader's usbplug stage keeps the maskrom USB
   protocol, so `rkdeveloptool ld` still reports *Maskrom* after a
   successful `db` — that is expected, just proceed. The usbplug state
   is lost on any USB replug/power-cycle; re-run `db` right before
   flashing if in doubt.

2. Write the wic image to the start of the eMMC:

   ```
   rkdeveloptool wl 0 <image>.rootfs.wic
   ```

3. Reboot the board:

   ```
   rkdeveloptool rd
   ```

The board now boots the flashed image from eMMC (watch the serial
console, 115200 baud on ttyS2).

### Erasing the eMMC (to allow SD boot)

The RK3568 BootROM prefers eMMC over SD, so a valid eMMC loader always
wins. To boot from SD, erase the eMMC first:

```
rkdeveloptool db MiniLoaderAll.bin
rkdeveloptool ef
```

### Flashing update.img

`rkdeveloptool` cannot unpack a Rockchip `update.img` directly; use
`upgrade_tool uf <image>.update-img` (binary-only tool from rkbin
`tools/`) in loader/MASKROM mode, or write the raw wic image with
`rkdeveloptool wl 0` as above — the resulting eMMC contents are
identical.

## AOM-5841 on SOM-DB2510

Maskrom mode is selected with DIP switch **SW4** on the SOM-DB2510 (per the
[AOM-5841 Debian 12 User Guide](https://docs.aim-linux.advantech.com/docs/processors/rockchip/RK3576/AOM-5841_wiki_data/AOM-5841_Debian12_User_Guide)):

| SW4 | Mode |
| --- | --- |
| All positions OFF | Normal boot |
| **Position 5 ON**, all others OFF | MASKROM mode — BootROM waits on USB OTG |

Use `MiniLoaderAll.bin` and `<image>.rootfs.wic` from
`tmp/deploy/images/aom5841-db2510/`. No `update.img` is built for this
machine. The steps below follow the RSB-4810 flow and have not been
verified on this board yet:

1. Power off the board and set SW4 position 5 to ON, all others to OFF.
2. Connect the carrier's micro-USB (OTG) port to the host and power on the
   board. In ATX mode, also press the power button.
3. Check that `rkdeveloptool ld` lists the device as *Maskrom*.
4. Set all SW4 positions back to OFF, so the board boots from eMMC after
   the reset.
5. Write the image and reboot:

   ```
   rkdeveloptool db MiniLoaderAll.bin
   rkdeveloptool wl 0 <image>.rootfs.wic
   rkdeveloptool rd
   ```

6. Disconnect the micro-USB cable. Linux uses this port in host mode, and
   a connected PC can keep feeding the carrier through it, so the board
   cannot power off.

The serial console is ttyS0 at 115200 baud (RS-232).

## Troubleshooting

| Symptom | Cause / fix |
| --- | --- |
| `ld` shows no device | Check J1 is on 1-2 (SOM-DB2510: SW4 position 5 is ON) during power-on, use the OTG (not host) USB port, try another cable. |
| "Getting flash info from device failed!" | Run `rkdeveloptool db MiniLoaderAll.bin` first. |
| `ld` still says *Maskrom* after `db` | Expected on RK356x — proceed with `wl`/`ef`. |
| Board boots old firmware after flash | Ensure J1 was returned to 2-3 (SOM-DB2510: SW4 all OFF) and power-cycle the board. |
| Board boots eMMC instead of SD | Erase the eMMC loader (`ef`) — see above. |
