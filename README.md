# Lily58 Cirque: ZMK configuration

[![Build ZMK](https://github.com/m42e/zmk-config/actions/workflows/build.yml/badge.svg)](https://github.com/m42e/zmk-config/actions/workflows/build.yml)

[ZMK](https://zmk.dev) firmware (v0.3) for a wireless split
[Lily58](https://github.com/kata0510/Lily58) with a trackpad and a display.

| | Left | Right |
| --- | --- | --- |
| Controller | nice!nano v2 | nice!nano v2 |
| Extra | nice!view | Cirque Pinnacle trackpad over I²C |
| Role | Central, connects to the host over USB or Bluetooth | Peripheral, sends to the left half |

## Keymap

![Keymap](keymap-drawer/lily58cirque.svg)

[keymap-drawer](https://github.com/caksoylar/keymap-drawer) regenerates this
image whenever [`config/lily58cirque.keymap`](config/lily58cirque.keymap) changes.

| Key | Layer | Contents |
| --- | --- | --- |
| Hold `ESC` | Nav | Arrows on `HJKL`; modifiers, mouse buttons and clipboard on the left |
| Hold `ENTER` | Sym | Programming symbols, the trackpad scrolls |
| Hold `BSPC` or `TAB` | Num | Digits on the home row, F-keys above |
| Hold `ESC` + `BSPC` | System | Bluetooth, operating system, media, bootloader |
| Tap `UML` | Umlaut | Then `A`, `O`, `U`, `S` or `E` for ä, ö, ü, ß or €, with Shift for Ä, Ö, Ü |

In the System layer, `1` to `5` select the Bluetooth profile and `B` toggles
between USB and Bluetooth output.

## Operating system detection

Umlauts and shortcuts such as copy, paste and moving by word depend on the
operating system. The keyboard detects it on connect, remembers it separately for
USB and each Bluetooth profile, and shows it on the nice!view.

Some systems cannot be told apart: iOS shows up as macOS, and desktop Linux over
Bluetooth as Windows. To correct this by hand for the current connection, use the
System layer:

| Key | Effect |
| --- | --- |
| `A` / `S` / `D` / `F` | Set Windows / macOS / Linux / iOS |
| `G` | Clear the setting and detect again |

Umlauts require a US layout on the host:

| System | Layout |
| --- | --- |
| Windows | US |
| macOS, iOS | US or ABC |
| Linux | English (intl., with AltGr dead keys), i.e. `us(altgr-intl)` |

## Building and flashing

GitHub Actions builds the firmware when the configuration changes. The
[Build ZMK](https://github.com/m42e/zmk-config/actions/workflows/build.yml)
workflow can also be started manually.

1. Download the firmware artifact from the run you want and unpack it.
2. Connect one half over USB and quickly press reset twice.
3. Copy the matching UF2 to the bootloader drive, then flash the other half with
   the same firmware version.

| Build | Purpose |
| --- | --- |
| `lily58cirque_left` | Left half |
| `lily58cirque_right` | Right half |
| `lily58cirque_right_softtap` | Alternative right half with software tap-to-click, polling and USB logs |
| `lily58cirque_right_debug` | Right half with verbose USB logging |
| `settings_reset` | Erases stored settings and pairings |

See [CIRQUE.md](CIRQUE.md) for notes on the trackpad, USB logging and
troubleshooting.

## Structure

| Path | Contents |
| --- | --- |
| `config/` | Keymap, settings and dependencies (`west.yml`) |
| `boards/shields/lily58cirque/` | Shield with pins, trackpad and split mapping |
| `zephyr/` | Custom code: operating system detection, display, trackpad startup and diagnostics |
| `dts/`, `include/` | Devicetree binding and headers for it |
| `keymap-drawer/` | Generated keymap images |
| `build.yaml` | Build matrix |

## Projects used

- [halfdane/cirque-input-module](https://github.com/halfdane/cirque-input-module): trackpad driver
- [mentaldesk/oskey](https://github.com/mentaldesk/oskey): key bindings per operating system
- [cormoran/zmk-feature-os-detection](https://github.com/cormoran/zmk-feature-os-detection):
  basis for the detection, MIT license, see [`zephyr/LICENSE.os-detection`](zephyr/LICENSE.os-detection)
