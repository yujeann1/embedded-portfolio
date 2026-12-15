# From capacitance to coffee moisture

**TESA Top Gun Rally #20 · Team TGR-36 · November 2026**

I was the team's sole developer for Track 1, Embedded Systems. Our track scored **23.45/26**. The five-person Thammasat University team earned **Gold Level** and placed **5th out of 56 teams** overall.

## Measuring a charge interval

I built the measurement circuit around an ESP32 and an LM393 comparator. A rising drive edge starts the timer measurement. The comparator output falls when the charging voltage reaches the threshold. The ESP32 MCPWM capture peripheral timestamps both edges, so software polling only has to enforce a timeout.

| Signal | ESP32 GPIO | Role |
| --- | --- | --- |
| Drive and start capture | 25 and 27 | Start charging and timestamp the rising edge |
| Comparator output | 26 | Timestamp the falling edge |
| Reference voltage | 34 | ADC input |
| Button and indicator | 32 and 2 | Request a batch and show activity |

The [capacitance sketch](CapacitanceMeter/CapacitanceMeter.ino) checks for missing or extra edges and rejects incomplete batches. Each displayed reading averages 64 valid charge intervals. The [compile-time tests](CapacitanceMeter/ButtonGateTests.h) cover contact bounce, a held button at startup, presses during measurement and clock rollover.

## Repeatability on the calibration set

I took 21 readings on the same four capacitors used for calibration. The component marked 10 pF had a reference value of 11.92 pF. Comparing against the printed label would have obscured the actual error.

| Reference (pF) | Readings | Mean (pF) | Relative bias |
| ---: | ---: | ---: | ---: |
| 6.45 | 5 | 6.552 | +1.58% |
| 11.92 | 3 | 11.593 | −2.74% |
| 15.84 | 7 | 15.993 | +0.97% |
| 22.23 | 6 | 22.667 | +1.96% |

These results describe repeat measurements under the original calibration conditions. A different probe or wiring layout needs fresh reference measurements. [Raw readings](measurements.csv) · [Analysis script](../results.py)

## Coffee probe

I adapted the circuit to measure a sample between two insulated plates. The [coffee sketch](CoffeeMeter/CoffeeMeter.ino) converts the mean charge interval into a moisture estimate using a [two-point linear fit](CoffeeMeter/CoffeeCalibration.h). The coefficients in this firmware snapshot belong to the original probe.

For the competition comparison, I used five readings per instrument per sample. The prototype averaged 7.10% versus 7.30% for the drier sample and 12.00% versus 10.52% for the wetter sample. The larger difference on the second sample is a reason to test more moisture levels before using this calibration on other beans.

Both sketches use a 9600 baud serial monitor. A stable release followed by a press starts a new batch.
