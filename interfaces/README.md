# Peripheral interfaces

These short excerpts come from my ESP32 lab exercises. Each setup used a separate circuit.

## SPI card reader

I used an MFRC522 reader to read a card identifier over SPI. After a successful read, the sketch prints the bytes over UART and ends the session.

```cpp
SPI.begin(18, 19, 23, 5);
rfid.PCD_Init();
```

The SPI pins are SCK 18, MISO 19, MOSI 23 and CS 5. The reader uses GPIO 22 for reset.

## I²C display

I initialized a 16×2 LCD and wrote to its first line, using GPIO 22 as the clock in this separate setup.

```cpp
Wire.begin(21, 22);
lcd.init();
lcd.backlight();
lcd.setCursor(0, 0);
lcd.print("Result");
```

## Button input

In the interrupt lab I counted falling edges on GPIO 4 with a 200 ms debounce interval. In the later measurement project I needed a held button to trigger exactly one reading. The [button state machine](../sensing/CapacitanceMeter/ButtonGate.h) requires a stable release before it accepts a new press. Its [tests](../sensing/CapacitanceMeter/ButtonGateTests.h) run during compilation.
