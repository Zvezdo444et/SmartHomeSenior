# SmartHomeSenior

**English** | [Русский](README.ru.md)

![C++](https://img.shields.io/badge/C%2B%2B-Arduino-orange?style=flat-square) ![Boards](https://img.shields.io/badge/Boards-UNO%20%2B%20Nano-blue?style=flat-square) ![License](https://img.shields.io/github/license/Zvezdo444et/SmartHomeSenior?style=flat-square)

Course project: a smart-home kit for elderly users. Two Arduino boards watch for gas and water leaks, turn the light on when someone enters and show alerts on a TFT display.

## Features

- **Gas leak detection** — MQ-5 sensor, two warning thresholds with an audible alarm
- **Water leak detection** — water sensor with its own threshold and buzzer pattern
- **Motion-based lighting** — HC-SR501 PIR sensor and a relay; the light stays on for a configured time after the last movement
- **Settings interface** — rotary encoder and 3.5-inch TFT display; thresholds and motion delay are edited from the menu
- **Persistent settings** — Nano stores thresholds in EEPROM, so they survive a power cut
- **Wireless link** — two HC-12 modules exchange readings, alarms and new settings between the boards
- **Backup power** — battery shields with charging over micro-USB

## Hardware

| Part | Board | Purpose |
| --- | --- | --- |
| Arduino UNO | master | TFT display, encoder, PCF8574, buzzer |
| Arduino Nano | sensors | MQ-5, water sensor, HC-SR501, relay, buzzer |
| HC-12 (2 pcs.) | both | 9600 baud serial link |
| 3.5" TFT LCD shield | UNO | status and settings screens |
| PCF8574 | UNO | GPIO expansion for the encoder and button |
| MQ-5, water sensor, HC-SR501 | Nano | inputs |
| Relay module, 2 buzzers | Nano / UNO | light control and alarms |

The full wiring diagram is in [docs/wiring-schematic.jpg](docs/wiring-schematic.jpg).

## Firmware

| File | Target | Description |
| --- | --- | --- |
| `display/display.ino` | Arduino UNO | UI, radio exchange, buzzer and settings screens |
| `NANO/NANO.ino` | Arduino Nano | sensor polling, relay, EEPROM and radio |

On startup Nano sends the saved thresholds over HC-12; the display waiting screen stays until they arrive. Alarms and readings are sent back to UNO as plain text commands (`Data,`, `GasLevel,`, `Warning,`); the display sends `Update,` commands when settings change.

## Building and uploading

Open each `.ino` in Arduino IDE, select the matching board and port, and upload. Required libraries:

- `Wire`, `EEPROM`, `SoftwareSerial` — built in
- [PCF8574](https://github.com/xreef/PCF8574_library)
- [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library)
- [MCUFRIEND_kbv](https://github.com/prenticedavid/MCUFRIEND_kbv)

If UNO cannot be flashed over USB, [docs/uno-via-nano-isp.md](docs/uno-via-nano-isp.md) explains how to use the Nano as an ISP programmer.

## Documentation

- [docs/explanatory-note.md](docs/explanatory-note.md) — full Russian explanatory note (analysis, requirements, design and testing)
- [docs/wiring-schematic.jpg](docs/wiring-schematic.jpg) — structural wiring diagram
- [docs/uno-via-nano-isp.md](docs/uno-via-nano-isp.md) — flashing UNO through Nano

## License

MIT — see [LICENSE](LICENSE).
