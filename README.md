# Embedded systems portfolio

I’m Napatkron Chiranonakarachok, a Computer Engineering student at Thammasat University. I work on ESP32 firmware, sensor interfaces and timing measurements.

| Project | What I built and measured | Start here |
| --- | --- | --- |
| **TESA Top Gun Rally #20** | A picofarad meter and a coffee moisture probe. My team earned Gold Level and ranked **5th of 56**. | [Firmware and calibration data](sensing/) |
| **Elevator dispatch panel** | An ESP32 panel connected to four simulated elevators. Median button-to-display time fell from **699 to 154 ms**. | [MQTT worker and timing tests](dispatch/) |
| **Dual-core traffic light** | A FreeRTOS controller with separate tasks for signal timing and the LCD/UART interface. | [State machine and task design](traffic/) |
| **Peripheral labs** | GPIO debouncing, SPI card reading and I²C display output. | [Interface examples](interfaces/) |

## Reproduce the measurements

Run `python results.py` from the repository root with Python 3.9 or later. The script uses only the standard library. It reads the [21 capacitance readings](sensing/measurements.csv) and [ten latency measurements](dispatch/latency.csv) and recomputes the summaries.

## Build the firmware

I compiled the three standalone sketches for the original dual-core ESP32 with Arduino-ESP32 3.3.12. The traffic light also uses LiquidCrystal I2C 1.1.2 by Frank de Brabander.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 sensing/CapacitanceMeter
arduino-cli compile --fqbn esp32:esp32:esp32 sensing/CoffeeMeter
arduino-cli compile --fqbn esp32:esp32:esp32 traffic/TrafficLight
```

The dispatch and peripheral pages contain selected excerpts. Each project page describes the hardware, what was simulated and how the results were obtained.
