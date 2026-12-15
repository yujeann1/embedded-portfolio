# Dual-core traffic light controller

I developed single-threaded and dual-core versions of a classroom traffic light model. This [FreeRTOS sketch](TrafficLight/TrafficLight.ino) separates the state transitions from the LCD and serial interface.

| Task | Core | Responsibility |
| --- | ---: | --- |
| Arduino loop | 1 | Read the night input, advance the state machine and update LEDs |
| UI task | 0 | Display state and remaining time, process serial commands |

Day mode cycles through green for 8 seconds, yellow for 2 seconds and red for 8 seconds. Night mode flashes yellow at 500 ms intervals. Leaving night mode starts with red.

## Bench checks

1. Connect the green, yellow and red LEDs with current-limiting resistors to GPIO 25, 26 and 27. Connect the 16×2 I²C LCD at address 0x27 to SDA 21 and SCL 22.
2. Hold the active-high night input on GPIO 4 low for day mode. The internal pull-up selects night mode if the input floats.
3. At 115200 baud, send `N` to request night mode. Send `D` to release the override. The sensor then controls the mode.

For this portfolio revision, the display task takes a coherent snapshot of the signal state and start time inside a critical section. The serial override uses an atomic flag. I²C operations run outside the critical section.

The revised sketch passed a compile check with Arduino-ESP32 3.3.12. LiquidCrystal I2C 1.1.2 declares AVR in its metadata, which produces a compatibility warning. Hardware verification of this revision is pending.
