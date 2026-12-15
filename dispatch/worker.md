# Sending an assignment request

This excerpt from the ESP32 panel shows the worker that publishes requests. The UI adds a request to a FreeRTOS queue and continues to process button presses, display updates and timeouts. The worker waits for a message, checks connection state and drops requests aged 2.5 seconds or more.

```cpp
// QoS 1 publish attempts its first transmission immediately. Keep socket waits
// in this worker so the panel loop can handle input, display and timeouts.
void publishRequests(void *) {
  PanelRequest request;
  for (;;) {
    if (xQueueReceive(outgoing, &request, portMAX_DELAY) != pdTRUE) continue;
    if ((xEventGroupGetBits(networkBits) & READY) &&
        millis() - request.queuedAt < 2500 &&
        esp_mqtt_client_publish(mqtt, REQ, request.payload, 0, 1, 0) >= 0) continue;
    Packet failure{};
    failure.failedSeq = request.seq;
    xQueueSend(replies, &failure, 0);
  }
}
```

A nonnegative publish result means the MQTT client accepted the request. The panel still needs a matching application reply before it can display an assigned car. On failure the worker posts the sequence number back to the UI.

[Latency measurements and test conditions](README.md)
