# Lily58 Cirque mit nice!nano v2

Der [Build 51528906735](https://github.com/m42e/zmk-config/actions/runs/51528906735)
registrierte das Repository über `ZMK_EXTRA_MODULES`, lud aber rechts
`zmk/app/boards/shields/lily58/lily58_right.overlay` und die gleichnamige
Standardkonfiguration. Damit fehlte der Pinnacle im Build. Der damalige
NACK lässt sich keiner Adresse sicher zuordnen.

Die Matrix verwendet nun `lily58cirque_left` und `lily58cirque_right`.
Der linke nice!view-Adapter nutzt die Displayleiste für SPI. Rechts nutzt
der Pinnacle die vorhandenen I²C-Pins D2/D3 bei 100 kHz und D1 als aktiven
High-Interrupt. Der Treiber aus `halfdane/cirque-input-module` meldet
relative Bewegungen. Tippen auf das Pad ist aktiviert. Wie in der
[ZMK-Dokumentation](https://zmk.dev/docs/hardware-integration/pointing)
beschrieben, verbindet Split-ID 0 das physische Gerät rechts über BLE mit dem
Listener links. Nur die linke Hälfte sendet HID-Berichte an den Host.

## Flashen und prüfen

1. Beide Hälften mit demselben Firmwarestand aktualisieren. Jeweils die
   gewünschte Hälfte per USB anschließen, zweimal kurz Reset drücken und
   genau eine passende UF2 auf das Bootloader-Laufwerk kopieren.
2. Links `lily58cirque_left.uf2` installieren. Rechts für den ersten Test
   `lily58cirque_right_debug.uf2` installieren. Beide Hälften einschalten.
3. Eine Taste der rechten Hälfte testen, dann mit dem Finger über das Pad
   streichen. Mausbewegung einmal mit USB-Ausgabe links und einmal mit
   Bluetooth-Ausgabe links prüfen. Das rechte USB-Kabel dient der Diagnose.
4. Nach dem Test rechts `lily58cirque_right.uf2` installieren. Das ausführliche
   Logging kann bei schnellen Bewegungen Meldungen verlieren und das Timing beeinflussen.

## USB-Log unter macOS

Rechts ein USB-Datenkabel verwenden. Falls nötig, zuerst `brew install tio`
ausführen. Mit `tio -l` den beim Anstecken hinzugekommenen Port identifizieren.
Den Gerätenamen im Beispiel ersetzen.

```sh
tio -l
tio -b 115200 /dev/cu.usbmodemXXXX
```

Beide rechten Builds lesen vor der Treiberinitialisierung die Firmware-ID und
wiederholen den Zugriff bei Bedarf etwa eine halbe Sekunde lang. Im Debug-Build
startet die Logausgabe nach sechs Sekunden, damit frühe Treibermeldungen über
USB sichtbar bleiben. `Before init: attempt=1` bedeutet, dass das Pad bereits
beim ersten Versuch geantwortet hat. Eine höhere Zahl weist auf eine verzögerte
Antwort hin. `Pinnacle init_res` ist der von Zephyr gespeicherte Betrag des
Fehlercodes, bei Erfolg 0.

Der zweite Test läuft etwa zehn Sekunden nach dem Booten. Wenn er schon vorbei
ist, rechts bei laufendem tio einmal Reset drücken. Bei geändertem Port erneut
verbinden. Mit Ctrl-T und anschließend Q die Sitzung beenden.

| Beobachtung | Bedeutung |
| --- | --- |
| `I2C ready=1 Pinnacle ready=1 DR=0` | Controller und Treiber sind initialisiert. DR ist zum Messzeitpunkt Low. |
| `0x2a FW_ID=… version=…` | Der gezielte Registerzugriff war erfolgreich. |
| `0x2a FW_ID read failed` | Der Zugriff auf 0x2A scheiterte. Den unmittelbar vorherigen I²C-Fehler prüfen. |
| `Pinnacle ready=0` bei erfolgreichem spätem Lesen | Die Initialisierung scheiterte früher. Bootmeldungen und Einschaltzeit der Versorgung prüfen. |
| `Using relative mode` | Der Treiber meldet die Betriebsart auf Fehlerstufe. Diese Zeile allein ist kein Fehler. |
| `HW DR asserted`, dann `Pinnacle Packets` | Der GPIO-Interrupt und das Lesen der Bewegungsdaten funktionieren. |
| `split id=0 … rc=0` | Der BLE-Transport hat das Ereignis angenommen. Die Hostausgabe gesondert testen. |
| `split id=0 … rc=-…` | Bei wiederholten Fehlern nach dem Verbinden beide Firmwarestände und die Split-Verbindung prüfen. |

Ein Settings-Reset ist für die Änderung normalerweise unnötig. Er löscht
gespeicherte Einstellungen und Bindungen. Bei hartnäckigen Kopplungsproblemen
erst beide Hälften neu starten. Nur als letzte Maßnahme auf beiden Hälften
`settings_reset-nice_nano_v2-zmk.uf2` booten, danach die jeweilige Firmware
erneut installieren und das alte Bluetooth-Gerät am Host entfernen und neu koppeln.
Ein Reset behebt keinen fehlgeschlagenen I²C-Zugriff.

## DR-Interrupt und optionales Polling

Beide rechten Builds verarbeiten Bewegungen über den DR-Interrupt an D1. Die
Firmware fragt das Pad im Normalbetrieb nicht zusätzlich ab.

In einem früheren Hardwaretest lieferte das Trackpad 53 Bewegungspakete über
I²C, obwohl der GPIO-Zähler bei null blieb. Für solche Fälle lässt sich
Polling zur Diagnose einschalten. Dazu in `build.yaml` beim betreffenden
rechten Build die `cmake-args` ergänzen:

```yaml
cmake-args: -DLILY58CIRQUE_ENABLE_POLLING=ON
```

Dann fragt `zephyr/pinnacle_poll.c` STATUS1 dauerhaft im Wachzustand ab und
startet bei gesetztem SW_DR (0x04) dieselbe Paketverarbeitung wie der
DR-Interrupt. Nur der Pinnacle-Treiber liest und
quittiert die Bewegungspakete. Dieser Zugriff auf `struct pinnacle_data`
ist an die in `config/west.yml` festgelegte Treiberversion gebunden.
Bei einem Treiberwechsel die Verarbeitung und das Quittieren erneut prüfen.

Nach Bewegung beträgt die Pause zwischen Abfragen 12 ms, nach einer halben
Sekunde ohne Daten 60 ms und im ZMK-Leerlauf 150 ms. Bei Fehlern wartet
die Firmware 500 ms. Polling kann die Akkulaufzeit verkürzen.

Nur mit Polling erscheint im Debug-Log jede Sekunde eine Zeile `poll STATUS1=…`.
Darin zählt `edges` beobachtete DR-Interrupts, `queued` die per
Polling eingeplanten Lesevorgänge und `split` die übergebenen Input-Events.
`errors` zählt Fehler beim Abfragen des Status und Einplanen der Arbeit.
Ein kurzer DR-Impuls kann zwischen den angezeigten Pegelwerten liegen.

Beim Test auch nach über 70 Sekunden und nach einer längeren Pause streichen.
Nach dem Tiefschlaf die Tastatur mit einer Taste aufwecken.

## Build-Prüfung

`zephyr/check.c` prüft bei jedem Build der beiden Shields die von Zephyr
aufgelösten Pins, Adresse, Split-Zuordnung und Rolle. Die Prüfungen laufen
über `zephyr/module.yml` auch im bestehenden GitHub-Workflow. Nur die rechte
USB-Logging-Variante bindet `zephyr/diagnostics.c` ein.
