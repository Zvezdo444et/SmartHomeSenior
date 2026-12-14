# SmartHomeSenior

[English](README.md) | **Русский**

![C++](https://img.shields.io/badge/C%2B%2B-Arduino-orange?style=flat-square) ![Платы](https://img.shields.io/badge/Платы-UNO%20%2B%20Nano-blue?style=flat-square) ![Лицензия](https://img.shields.io/github/license/Zvezdo444et/SmartHomeSenior?style=flat-square)

Курсовой проект: программно-аппаратный комплекс «Умный дом пенсионера». Две платы Arduino следят за утечками газа и воды, включают свет по движению и выводят тревоги на TFT-дисплей.

## Возможности

- **Контроль газа** — датчик MQ-5, два порога предупреждения и звуковая тревога
- **Контроль воды** — датчик уровня воды со своим порогом и отдельным звуковым сигналом
- **Освещение по движению** — датчик HC-SR501 PIR и реле; свет гаснет через заданное время после последнего движения
- **Интерфейс настроек** — энкодер и 3,5-дюймовый TFT-дисплей, пороги и время задержки меняются из меню
- **Сохранение настроек** — Nano хранит пороги в EEPROM, они не теряются при отключении питания
- **Беспроводная связь** — два модуля HC-12 передают между платами показания, тревоги и новые настройки
- **Резервное питание** — battery shield с зарядкой через micro-USB

## Оборудование

| Компонент | Плата | Назначение |
| --- | --- | --- |
| Arduino UNO | основная | TFT-дисплей, энкодер, PCF8574, зуммер |
| Arduino Nano | датчики | MQ-5, датчик воды, HC-SR501, реле, зуммер |
| HC-12 (2 шт.) | обе | последовательная связь на 9600 бод |
| 3,5" TFT LCD shield | UNO | статус и меню настроек |
| PCF8574 | UNO | расширение GPIO для энкодера и кнопки |
| MQ-5, датчик воды, HC-SR501 | Nano | входные сигналы |
| Реле, 2 зуммера | Nano / UNO | управление светом и тревоги |

Полная схема подключения — в [docs/wiring-schematic.jpg](docs/wiring-schematic.jpg).

## Прошивка

| Файл | Плата | Описание |
| --- | --- | --- |
| `display/display.ino` | Arduino UNO | интерфейс, радиообмен, зуммер, экраны настроек |
| `NANO/NANO.ino` | Arduino Nano | опрос датчиков, реле, EEPROM и радио |

При включении Nano отправляет сохранённые пороги по HC-12; стартовый экран ждёт их получения. Показания и тревоги уходят на UNO текстовыми командами (`Data,`, `GasLevel,`, `Warning,`), а дисплей при изменении настроек шлёт `Update,`.

## Сборка и загрузка

Откройте каждый `.ino` в Arduino IDE, выберите нужную плату и порт, загрузите прошивку. Нужные библиотеки:

- `Wire`, `EEPROM`, `SoftwareSerial` — встроенные
- [PCF8574](https://github.com/xreef/PCF8574_library)
- [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library)
- [MCUFRIEND_kbv](https://github.com/prenticedavid/MCUFRIEND_kbv)

Если UNO не прошивается через USB, в [docs/uno-via-nano-isp.md](docs/uno-via-nano-isp.md) описана прошивка через Nano в режиме ISP.

## Документация

- [docs/explanatory-note.md](docs/explanatory-note.md) — полная пояснительная записка (анализ, требования, проектирование и тестирование)
- [docs/wiring-schematic.jpg](docs/wiring-schematic.jpg) — структурная электрическая схема
- [docs/uno-via-nano-isp.md](docs/uno-via-nano-isp.md) — прошивка UNO через Nano

## Лицензия

MIT — см. [LICENSE](LICENSE).
