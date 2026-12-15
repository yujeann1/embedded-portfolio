#include <Arduino.h>
#include "CoffeeCalibration.h"
#include "driver/gpio.h"
#include "driver/mcpwm_cap.h"
#include "ButtonGate.h"
#include "ButtonGateTests.h"

#if !CONFIG_IDF_TARGET_ESP32
#error "Select ESP32 Dev Module / DOIT ESP32 DEVKIT V1 (original ESP32)."
#endif

// TGR-36 coffee moisture meter. One press measures one fresh batch.
// Wiring MUST retain v1.3 hysteresis: 10k from LM393 pin1 to pin3.
// GPIO32 button goes to GND and uses the ESP32 INTERNAL pull-up.
// Board LED test: GPIO2 HIGH = on, LOW = off (2026-11-17).
constexpr int LED_GPIO = 2;
constexpr int LED_ACTIVE_LEVEL = HIGH;
static_assert(LED_GPIO == -1 || LED_GPIO == 2, "This LED test covers GPIO2 only");
static_assert(LED_ACTIVE_LEVEL == HIGH || LED_ACTIVE_LEVEL == LOW, "Invalid LED level");

constexpr gpio_num_t DRIVE = GPIO_NUM_25;
constexpr gpio_num_t START = GPIO_NUM_27;
constexpr gpio_num_t STOP  = GPIO_NUM_26;
constexpr gpio_num_t BTN   = GPIO_NUM_32;
constexpr int VREF = 34;
constexpr unsigned SAMPLES = 64;
constexpr uint32_t DISCHARGE_US = 5000;  // Fixed at EVERY boot. No d command needed.
constexpr uint32_t TIMEOUT_US = 3000;
constexpr uint32_t GUARD_US = 50;
constexpr uint32_t LED_PULSE_MS = 200;
mcpwm_cap_timer_handle_t timerHandle = nullptr;
mcpwm_cap_channel_handle_t startHandle = nullptr;
mcpwm_cap_channel_handle_t stopHandle = nullptr;
uint32_t captureHz = 0;
portMUX_TYPE captureMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool armed = false;
volatile uint32_t startTick = 0, stopTick = 0;
volatile uint32_t startEdges = 0, stopEdges = 0;
ButtonGate button;

static bool IRAM_ATTR captured(mcpwm_cap_channel_handle_t channel,
                              const mcpwm_capture_event_data_t *event, void *) {
  portENTER_CRITICAL_ISR(&captureMux);
  if (armed) {
    if (channel == startHandle) {
      if (startEdges == 0) startTick = event->cap_value;
      startEdges = startEdges + 1;
    } else if (channel == stopHandle) {
      if (stopEdges == 0) stopTick = event->cap_value;
      stopEdges = stopEdges + 1;
    }
  }
  portEXIT_CRITICAL_ISR(&captureMux);
  return false;
}

enum Status : uint8_t {
  SAMPLE_OK, START_NOT_LOW, OUT_NOT_HIGH, NO_BOTH, NO_START, NO_STOP,
  MULTI_EDGE, BAD_DELTA, END_LEVEL
};
const char *statusName[] = {
  "OK", "START_NOT_LOW", "OUT_NOT_HIGH", "NO_BOTH", "NO_START", "NO_STOP",
  "MULTI_EDGE", "BAD_DELTA", "END_LEVEL"
};
struct Sample { uint32_t ticks; Status status; };

void setLed(bool on) {
  if (LED_GPIO >= 0) {
    gpio_set_level((gpio_num_t)LED_GPIO, on ? LED_ACTIVE_LEVEL : !LED_ACTIVE_LEVEL);
  }
}

void must(esp_err_t err, const char *operation) {
  if (err == ESP_OK) return;
  gpio_set_level(DRIVE, 0);
  setLed(false);
  Serial.printf("TGR-36\r\nInitialization error = %s: %s\r\n\r\n", operation, esp_err_to_name(err));
  Serial.flush();
  while (true) delay(1000);
}

void setupCapture() {
  mcpwm_capture_timer_config_t tc = {};
  tc.group_id = 0;
  tc.clk_src = MCPWM_CAPTURE_CLK_SRC_DEFAULT;
  tc.resolution_hz = 0;
  must(mcpwm_new_capture_timer(&tc, &timerHandle), "new timer");

  mcpwm_capture_channel_config_t cc = {};
  cc.gpio_num = START;
  cc.prescale = 1;
  cc.flags.pos_edge = true;
  must(mcpwm_new_capture_channel(timerHandle, &cc, &startHandle), "start channel");
  cc.gpio_num = STOP;
  cc.flags.pos_edge = false;
  cc.flags.neg_edge = true;
  must(mcpwm_new_capture_channel(timerHandle, &cc, &stopHandle), "stop channel");

  mcpwm_capture_event_callbacks_t cb = {};
  cb.on_cap = captured;
  must(mcpwm_capture_channel_register_event_callbacks(startHandle, &cb, nullptr), "start callback");
  must(mcpwm_capture_channel_register_event_callbacks(stopHandle, &cb, nullptr), "stop callback");
  must(mcpwm_capture_timer_enable(timerHandle), "enable timer");
  must(mcpwm_capture_timer_start(timerHandle), "start timer");
  must(mcpwm_capture_timer_get_resolution(timerHandle, &captureHz), "resolution");
  if (captureHz == 0) must(ESP_FAIL, "zero capture resolution");
  // Channels remain disabled while idle, reading ADC, and transmitting results.
}

Sample measureOne();
Sample measureOne() {
  gpio_set_level(DRIVE, 0);
  delayMicroseconds(DISCHARGE_US);
  if (gpio_get_level(START) != 0) return {0, START_NOT_LOW};
  if (gpio_get_level(STOP) != 1) return {0, OUT_NOT_HIGH};

  portENTER_CRITICAL(&captureMux);
  startEdges = 0;
  stopEdges = 0;
  startTick = 0;
  stopTick = 0;
  armed = true;
  portEXIT_CRITICAL(&captureMux);

  uint32_t waitStart = micros();  // timeout only; actual timestamps come from capture
  gpio_set_level(DRIVE, 1);
  while ((uint32_t)(micros() - waitStart) < TIMEOUT_US) {
    portENTER_CRITICAL(&captureMux);
    bool complete = startEdges != 0 && stopEdges != 0;
    portEXIT_CRITICAL(&captureMux);
    if (complete) break;
    delayMicroseconds(1);
  }
  delayMicroseconds(GUARD_US);
  portENTER_CRITICAL(&captureMux);
  armed = false;
  uint32_t firstStart = startTick, firstStop = stopTick;
  uint32_t starts = startEdges, stops = stopEdges;
  portEXIT_CRITICAL(&captureMux);
  int startEnd = gpio_get_level(START), stopEnd = gpio_get_level(STOP);
  gpio_set_level(DRIVE, 0);

  uint32_t dt = firstStop - firstStart;
  uint64_t maxTicks = (uint64_t)captureHz * TIMEOUT_US / 1000000ULL;
  if (!starts && !stops) return {0, NO_BOTH};
  if (!starts) return {0, NO_START};
  if (!stops) return {0, NO_STOP};
  if (starts != 1 || stops != 1) return {0, MULTI_EDGE};
  if (dt == 0 || dt > maxTicks) return {0, BAD_DELTA};
  if (startEnd != 1 || stopEnd != 0) return {0, END_LEVEL};
  return {dt, SAMPLE_OK};
}

void measureAndSend() {
  setLed(true);
  delay(LED_PULSE_MS);
  setLed(false);

  // Keep the ADC warm-up and capture timing used during calibration.
  for (unsigned i = 0; i < 32; ++i) {
    (void)analogReadMilliVolts(VREF);
    delay(1);
  }
  Serial.flush();
  delay(20);
  Sample samples[SAMPLES] = {};
  must(mcpwm_capture_channel_enable(startHandle), "enable start");
  must(mcpwm_capture_channel_enable(stopHandle), "enable stop");
  for (unsigned i = 0; i < SAMPLES; ++i) samples[i] = measureOne();
  must(mcpwm_capture_channel_disable(stopHandle), "disable stop");
  must(mcpwm_capture_channel_disable(startHandle), "disable start");
  gpio_set_level(DRIVE, 0);

  uint64_t totalTicks = 0;
  for (const Sample &sample : samples) {
    if (sample.status != SAMPLE_OK) {
      Serial.printf("TGR-36\r\nMeasurement error = %s\r\n\r\n", statusName[sample.status]);
      return;
    }
    totalTicks += sample.ticks;
  }

  const double percent = coffee::moisturePercent(totalTicks, SAMPLES, captureHz);
  if (!(percent >= 0.0 && percent <= 100.0)) {
    Serial.print("TGR-36\r\nMeasurement error = out of physical range\r\n\r\n");
    return;
  }
  Serial.printf("TGR-36\r\nMoisture Level = %.2f %%\r\n\r\n", percent);
}

void setup() {
  Serial.begin(9600);
  gpio_set_level(DRIVE, 0);
  must(gpio_set_direction(DRIVE, GPIO_MODE_OUTPUT), "drive pin");
  must(gpio_set_direction(BTN, GPIO_MODE_INPUT), "button pin");
  must(gpio_set_pull_mode(BTN, GPIO_PULLUP_ONLY), "button pull-up");
  if (LED_GPIO >= 0) {
    setLed(false);
    must(gpio_set_direction((gpio_num_t)LED_GPIO, GPIO_MODE_OUTPUT), "LED pin");
  }
  analogReadResolution(12);
  analogSetPinAttenuation(VREF, ADC_11db);
  // No Wi-Fi/Bluetooth initialization.
  setupCapture();
  button.reset(gpio_get_level(BTN) == HIGH, millis());
}

void loop() {
  if (button.update(gpio_get_level(BTN) == HIGH, millis())) {
    measureAndSend();
    button.reset(gpio_get_level(BTN) == HIGH, millis());
  }
  delay(1);
}
