# ESP32 elevator dispatch panel

I wired and tested a physical seventh-floor panel with a button, a potentiometer and an I²C OLED. Node-RED simulated four cars serving nine floors. The panel accepted simulated card IDs over serial and sent destination requests through Mosquitto.

## Where the delay came from

Two diagnostic requests took about a second to reach the broker. The replies appeared at the broker about a millisecond later. That pointed to the outgoing path on the ESP32.

I moved the first QoS 1 publish attempt into a dedicated FreeRTOS task. The UI sends a request to the worker through a queue and continues servicing the screen and timeouts. [Read the worker excerpt](worker.md).

## Button edge to OLED assignment

On the first prototype I selected floor 9 from floor 7 and measured from the physical button edge to the assignment appearing on screen. Each version ran five times on the test board and local hotspot.

| Version | Minimum | Median | Maximum | Within 1 second |
| --- | ---: | ---: | ---: | ---: |
| Original publish path | 373 ms | 699 ms | 1,272 ms | 3/5 |
| Dedicated publish task | 112 ms | 154 ms | 412 ms | 5/5 |

The median fell by **78%**. These are end-to-end measurements from a small local trial, including input, network and display time. [Raw trials](latency.csv) · [Recompute the result](../results.py)

## Dispatch check

In the second prototype, the simulated dispatcher evaluated four candidates for a trip from floor 7 to 9. Car A had a projected trip time of 19 seconds and B had 38 seconds. C exceeded the load threshold and D was offline. The physical panel displayed A in 261 ms. This separate run is excluded from the benchmark above.

I used Codex to help develop the firmware and flows and analyze timings. I assembled the panel and performed the physical tests.
