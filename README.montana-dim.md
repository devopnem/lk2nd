# lk2nd for Motorola Moto G5S (montana) with dimmed backlight

This branch adds an opt-in, lower backlight brightness for the **Motorola Moto
G5S (montana)** in lk2nd. It is intended for development on the device: the
stock Motorola `aboot` leaves the PMI8950 WLED backlight at full brightness,
which is uncomfortable in a dark room.

## What it changes

- Adds `lk2nd/device/backlight.c`, a small PMI8950 WLED brightness helper.
- Adds the `lk2nd,backlight-percent` device-tree property, implemented for the
  QPNP WLED backlight:
  ```dts
  lk2nd,backlight-percent = <15>;
  ```
- Enables it for `montana` in
  `lk2nd/device/dts/msm8952/msm8937-mtp.dts`.
- Dims the fbcon white/silver text colors used by the fastboot menu.

The WLED helper deliberately does **not** call `qpnp_wled_init()`. Stock
`aboot` has already configured the current limit, OVP, CABC and LAB/IBB
regulators. Only the active-string brightness registers and the SYNC register
are changed, so Linux `qcom-wled` and the downstream `qpnp-wled` driver can
still take over normally.

## Build

Requirements are the same as upstream lk2nd: `make`, Python 3,
`arm-none-eabi-gcc`, `dtc` and `libfdt`.

```sh
make -j$(nproc) TOOLCHAIN_PREFIX=arm-none-eabi- lk2nd-msm8952
```

The image is written to:

```text
build-lk2nd-msm8952/lk2nd.img
```

## Download a prebuilt image

Every push to this branch builds `lk2nd-msm8952` in GitHub Actions. Open the
latest workflow run and download the `lk2nd-msm8952-montana-*` artifact.

Tagged releases (`v*`) attach `lk2nd.img` directly to the GitHub release.

## Test and flash

Test with a tethered boot first; this does not modify flash:

```sh
fastboot boot build-lk2nd-msm8952/lk2nd.img
```

Hold **Volume Down** while lk2nd starts to stay in its fastboot menu. The
backlight should be dimmed and the menu text should still be readable.

Check the lk2nd log:

```sh
fastboot oem log
fastboot get_staged /dev/stdout | grep -i wled
```

Expected:

```text
wled: dimmed backlight to 614/4095 (15%, strings mask 0x7)
```

If the stock bootloader configured 9-bit dimming, it will be `76/511`
instead.

Flash permanently once verified:

```sh
fastboot flash lk2nd build-lk2nd-msm8952/lk2nd.img
```

## Note about the first bright moment

The backlight is lowered by lk2nd itself, before lk2nd draws its menu. Any
bright phase **before** that is the stock Motorola bootloader/fastboot screen,
which runs before lk2nd and cannot be dimmed by lk2nd.

On the tested device the lk2nd log shows the WLED update at ~140 ms:

```text
[140] wled: dimmed backlight to 614/4095 (15%, strings mask 0x7)
[150] Detected device: Motorola Moto G5S (montana)
[180] Display refresh
```

Removing that remaining stock-bootloader brightness would require modifying or
replacing the stock `aboot`, which is outside the scope of this change.

## Upstream status

This is intentionally a fork/branch rather than an upstream lk2nd change:

- Backlight/display control is device-specific and has previously been
  considered out of scope for lk2nd.
- The fbcon color change is global and affects other devices.
- The 15% value is a device/user preference.

The WLED part is written as a generic opt-in DT property so it can be cleaned
up and proposed upstream separately if there is interest.

## Credits

Based on [msm8916-mainline/lk2nd](https://github.com/msm8916-mainline/lk2nd).
WLED register definitions and initialization order come from lk2nd's existing
`dev/qpnp_wled` and `dev/pmic/pm8x41` drivers.

License: BSD-3-Clause, same as lk2nd.
