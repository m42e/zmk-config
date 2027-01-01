# Lily58 Cirque with nice!nano v2

[Build 51528906735](https://github.com/m42e/zmk-config/actions/runs/51528906735)
registered the repository via `ZMK_EXTRA_MODULES`, but for the right half it loaded
`zmk/app/boards/shields/lily58/lily58_right.overlay` and the default configuration
of the same name. The Pinnacle was therefore missing from the build. The NACK seen
at the time cannot be attributed to an address with certainty.

The matrix now uses `lily58cirque_left` and `lily58cirque_right`.
The nice!view adapter on the left uses the display header for SPI. On the right,
the Pinnacle uses the existing I²C pins D2/D3 at 100 kHz and D1 as an active-high
interrupt. The driver from `halfdane/cirque-input-module` reports relative
movement. Tapping on the pad is enabled. As described in the
[ZMK documentation](https://zmk.dev/docs/hardware-integration/pointing),
split ID 0 connects the physical device on the right to the listener on the left
over BLE. Only the left half sends HID reports to the host.

## SoftTap alternative

Pair the standard `lily58cirque_left.uf2` with either right-hand firmware.
The standard `lily58cirque_right.uf2` uses the Pinnacle relative mode and
hardware taps. Choose `lily58cirque_right_softtap.uf2` if movement works
but the hardware button bits stay asserted. Only the right half changes.

SoftTap converts absolute samples to relative movement. It reverses sensor Y
before the shield swaps axes, correcting horizontal movement on the tested
assembly. A contact lasting up to 210 ms with at most 40 units of travel
on each axis from its starting point produces a left click. It ignores
hardware button bits and retries the reset command up to four attempts.

This variant retains USB logs and polling alongside DR interrupts, which
can reduce battery life. Look for `SOFTTAP up` and `click=1` in the logs.
The extra `cirque_softtap` shield applies `zephyr/softtap.patch` to a
build-local copy of the Cirque driver using the `patch` utility. Recheck
the patch when updating the pinned module in `config/west.yml`.

## Flashing and testing

1. Update both halves to the same firmware version. For each half, connect it over
   USB, quickly press reset twice and copy exactly one matching UF2 to the
   bootloader drive.
2. Install `lily58cirque_left.uf2` on the left. For the first test, install
   `lily58cirque_right_debug.uf2` on the right. Switch on both halves.
3. Test a key on the right half, then move a finger across the pad. Check mouse
   movement once with the left half set to USB output and once with it set to
   Bluetooth output. The USB cable on the right is for diagnostics.
4. After the test, install `lily58cirque_right.uf2` on the right. During fast
   movement, the verbose logging can drop messages and affect timing.

## USB log on macOS

Use a USB data cable on the right half. If necessary, run `brew install tio`
first. Use `tio -l` to identify the port that appeared when you plugged it in.
Replace the device name in the example.

```sh
tio -l
tio -b 115200 /dev/cu.usbmodemXXXX
```

Before the driver initializes, all right-hand builds read the firmware ID and
retry for about half a second if needed. In the debug build, log output starts
after six seconds so that early driver messages remain visible over USB.
`Before init: attempt=1` means that the pad responded on the first attempt. A
higher number indicates a delayed response. `Pinnacle init_res` is the absolute
value of the error code stored by Zephyr, 0 on success.

The second test runs about ten seconds after boot. If it has already passed, press
reset once on the right half while tio is running. Reconnect if the port changed.
End the session with Ctrl-T followed by Q.

| Observation | Meaning |
| --- | --- |
| `I2C ready=1 Pinnacle ready=1 DR=0` | Controller and driver are initialized. DR is low at the time of measurement. |
| `0x2a FW_ID=… version=…` | The targeted register access succeeded. |
| `0x2a FW_ID read failed` | Access to 0x2A failed. Check the I²C error immediately before it. |
| `Pinnacle ready=0` with a successful late read | Initialization failed earlier. Check the boot messages and the power-on time of the supply. |
| `Using relative mode` | The driver reports its operating mode at error level. This line alone is not an error. |
| `HW DR asserted`, then `Pinnacle Packets` | The GPIO interrupt and reading the movement data work. |
| `split id=0 … rc=0` | The BLE transport accepted the event. Test the host output separately. |
| `split id=0 … rc=-…` | If errors repeat after connecting, check both firmware versions and the split connection. |

A settings reset is normally unnecessary for this change. It erases stored
settings and bonds. For persistent pairing problems, restart both halves first.
Only as a last resort, boot `settings_reset-nice_nano_v2-zmk.uf2` on both halves,
then reinstall the respective firmware, remove the old Bluetooth device on the host
and pair again. A reset does not fix failed I²C access.

## DR interrupt and optional polling

The standard and debug builds process movement via the DR interrupt on D1. In normal
operation, the firmware does not poll the pad in addition.

In an earlier hardware test, the trackpad delivered 53 movement packets over I²C
although the GPIO counter stayed at zero. For such cases, polling can be enabled
for diagnostics. To do so, extend the `cmake-args` of the relevant right-hand build
in `build.yaml`:

```yaml
cmake-args: -DLILY58CIRQUE_ENABLE_POLLING=ON
```

`zephyr/pinnacle_poll.c` then polls STATUS1 continuously while awake and, when
SW_DR (0x04) is set, starts the same packet processing as the DR interrupt. Only
the Pinnacle driver reads and acknowledges the movement packets. This access to
`struct pinnacle_data` is tied to the driver version pinned in `config/west.yml`.
When changing the driver, recheck the processing and acknowledgement.

The interval between polls is 12 ms after movement, 60 ms after half a second
without data and 150 ms when ZMK is idle. After errors, the firmware waits 500 ms.
Polling can shorten battery life.

Only with polling does the debug log show a `poll STATUS1=…` line every second.
In it, `edges` counts observed DR interrupts, `queued` the reads scheduled by
polling, and `split` the input events handed over. `errors` counts failures when
polling the status and scheduling the work. A short DR pulse can fall between the
displayed level readings.

When testing, also swipe after more than 70 seconds and after a longer pause.
After deep sleep, wake the keyboard with a key.

## Build checks

On every build of the two shields, `zephyr/check.c` checks the pins, address, split
mapping and role as resolved by Zephyr. Through `zephyr/module.yml`, the checks
also run in the existing GitHub workflow. Only the right-hand USB logging variant
includes `zephyr/diagnostics.c`.
