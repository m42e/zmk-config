# Lily58 Cirque: ZMK-Konfiguration

[![Build ZMK](https://github.com/m42e/zmk-config/actions/workflows/build.yml/badge.svg)](https://github.com/m42e/zmk-config/actions/workflows/build.yml)

[ZMK](https://zmk.dev)-Firmware (v0.3) für ein kabelloses, geteiltes
[Lily58](https://github.com/kata0510/Lily58) mit Trackpad und Display.

| | Links | Rechts |
| --- | --- | --- |
| Controller | nice!nano v2 | nice!nano v2 |
| Zusatz | nice!view | Cirque-Pinnacle-Trackpad über I²C |
| Rolle | Zentrale, verbindet sich per USB oder Bluetooth mit dem Host | Peripherie, sendet an die linke Hälfte |

## Tastenbelegung

![Tastenbelegung](keymap-drawer/lily58cirque.svg)

Das Bild erzeugt [keymap-drawer](https://github.com/caksoylar/keymap-drawer)
bei jeder Änderung an [`config/lily58cirque.keymap`](config/lily58cirque.keymap) neu.

| Taste | Layer | Inhalt |
| --- | --- | --- |
| `ESC` halten | Nav | Pfeile auf `HJKL`, links Modifier, Maustasten und Zwischenablage |
| `ENTER` halten | Sym | Programmier-Symbole, das Trackpad scrollt |
| `BSPC` oder `TAB` halten | Num | Ziffern auf der Grundreihe, F-Tasten darüber |
| `ESC` + `BSPC` halten | System | Bluetooth, Betriebssystem, Medien, Bootloader |
| `UML` tippen | Umlaut | Danach `A`, `O`, `U`, `S` oder `E` für ä, ö, ü, ß oder €, mit Shift Ä, Ö, Ü |

Im System-Layer wählen `1` bis `5` das Bluetooth-Profil, `B` wechselt zwischen
USB- und Bluetooth-Ausgabe.

## Betriebssystem-Erkennung

Kürzel wie Kopieren, Einfügen oder wortweises Springen und die Umlaute hängen
vom Betriebssystem ab. Die Tastatur erkennt es beim Verbinden, merkt es sich
getrennt für USB und jedes Bluetooth-Profil und zeigt es auf dem nice!view an.

Nicht alle Systeme lassen sich unterscheiden: iOS erscheint als macOS,
Desktop-Linux über Bluetooth als Windows. Von Hand korrigieren lässt sich das
im System-Layer für den aktuellen Anschluss:

| Taste | Wirkung |
| --- | --- |
| `A` / `S` / `D` / `F` | Windows / macOS / Linux / iOS festlegen |
| `G` | Festlegung löschen und neu erkennen |

Die Umlaute setzen am Host eine US-Belegung voraus:

| System | Belegung |
| --- | --- |
| Windows | US |
| macOS, iOS | US oder ABC |
| Linux | English (intl., with AltGr dead keys), also `us(altgr-intl)` |

## Bauen und flashen

GitHub Actions baut die Firmware bei Änderungen an der Konfiguration. Der
Workflow [Build ZMK](https://github.com/m42e/zmk-config/actions/workflows/build.yml)
lässt sich auch von Hand starten.

1. Im gewünschten Lauf das Firmware-Artefakt herunterladen und entpacken.
2. Eine Hälfte per USB anschließen und zweimal kurz Reset drücken.
3. Die passende UF2 auf das Bootloader-Laufwerk kopieren, danach die andere
   Hälfte mit demselben Firmwarestand flashen.

| Build | Zweck |
| --- | --- |
| `lily58cirque_left` | Linke Hälfte |
| `lily58cirque_right` | Rechte Hälfte |
| `lily58cirque_right_debug` | Rechte Hälfte mit ausführlichem USB-Log |
| `settings_reset` | Löscht gespeicherte Einstellungen und Kopplungen |

Hinweise zum Trackpad, zum USB-Log und zur Fehlersuche stehen in
[CIRQUE.md](CIRQUE.md).

## Aufbau

| Pfad | Inhalt |
| --- | --- |
| `config/` | Keymap, Einstellungen und Abhängigkeiten (`west.yml`) |
| `boards/shields/lily58cirque/` | Shield mit Pins, Trackpad und Split-Zuordnung |
| `zephyr/` | Eigener Code: Betriebssystem-Erkennung, Anzeige, Trackpad-Start und Diagnose |
| `dts/`, `include/` | Devicetree-Binding und Header dazu |
| `keymap-drawer/` | Erzeugte Bilder der Belegung |
| `build.yaml` | Build-Matrix |

## Verwendete Projekte

- [halfdane/cirque-input-module](https://github.com/halfdane/cirque-input-module): Treiber für das Trackpad
- [mentaldesk/oskey](https://github.com/mentaldesk/oskey): Tasten je nach Betriebssystem
- [cormoran/zmk-feature-os-detection](https://github.com/cormoran/zmk-feature-os-detection):
  Grundlage der Erkennung, MIT-Lizenz, siehe [`zephyr/LICENSE.os-detection`](zephyr/LICENSE.os-detection)
