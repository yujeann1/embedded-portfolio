#include <Arduino.h>
#include <atomic>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const int PIN_GREEN = 25;
const int PIN_YELLOW = 26;
const int PIN_RED = 27;
const int PIN_NIGHT_SENSOR = 4;

LiquidCrystal_I2C lcd(0x27, 16, 2);

enum State {
  GREEN,
  YELLOW,
  RED,
  NIGHT_ON,
  NIGHT_OFF
};

State state = GREEN;

unsigned long tEnter = 0;
std::atomic<bool> remoteNightOverride{false};
portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;

bool isNight() {
  return (digitalRead(PIN_NIGHT_SENSOR) == HIGH)
         || remoteNightOverride;
}

unsigned long elapsed() {
  return millis() - tEnter;
}

void apply() {
  digitalWrite(PIN_GREEN, state == GREEN);

  digitalWrite(
    PIN_YELLOW,
    state == YELLOW || state == NIGHT_ON
  );

  digitalWrite(PIN_RED, state == RED);
}

void enter(State newState) {
  // The UI must see the new state and its start time together.
  portENTER_CRITICAL(&stateMux);
  state = newState;
  tEnter = millis();
  portEXIT_CRITICAL(&stateMux);
  apply();
}

void updateLCDState(State current) {
  lcd.setCursor(0, 0);

  switch (current) {
    case GREEN:
      lcd.print("State: GREEN    ");
      break;

    case YELLOW:
      lcd.print("State: YELLOW   ");
      break;

    case RED:
      lcd.print("State: RED      ");
      break;

    case NIGHT_ON:
      lcd.print("State: NIGHT ON ");
      break;

    case NIGHT_OFF:
      lcd.print("State: NIGHT OFF");
      break;
  }
}

void TaskCore0_UI(void *pvParameters) {
  State lastLCDState = GREEN;
  bool firstRun = true;
  int lastRemainingSec = -1;

  for (;;) {
    portENTER_CRITICAL(&stateMux);
    State current = state;
    unsigned long startedAt = tEnter;
    portEXIT_CRITICAL(&stateMux);
    // Keep I2C transfers outside the critical section.

    if (firstRun || current != lastLCDState) {
      updateLCDState(current);

      lastLCDState = current;
      lastRemainingSec = -1;
      firstRun = false;
    }

    int totalTimeSec = 0;

    if (current == GREEN || current == RED) {
      totalTimeSec = 8;
    }
    else if (current == YELLOW) {
      totalTimeSec = 2;
    }

    if (totalTimeSec > 0) {
      int remaining =
        totalTimeSec - int((millis() - startedAt) / 1000);

      if (remaining < 0) {
        remaining = 0;
      }

      if (remaining != lastRemainingSec) {
        lcd.setCursor(0, 1);
        lcd.print("Time Left: ");
        lcd.print(remaining);
        lcd.print("s   ");

        lastRemainingSec = remaining;
      }
    }
    else {
      if (lastRemainingSec != 99) {
        lcd.setCursor(0, 1);
        lcd.print("MODE: FLASHING  ");
        lastRemainingSec = 99;
      }
    }

    if (Serial.available() > 0) {
      char cmd = Serial.read();

      if (cmd == 'N' || cmd == 'n') {
        remoteNightOverride = true;
      }
      else if (cmd == 'D' || cmd == 'd') {
        remoteNightOverride = false;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_GREEN, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_RED, OUTPUT);

  pinMode(PIN_NIGHT_SENSOR, INPUT_PULLUP);

  Wire.begin(21, 22);
  Wire.setClock(100000);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Traffic System");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  delay(1000);

  enter(GREEN);

  BaseType_t created = xTaskCreatePinnedToCore(
    TaskCore0_UI,
    "UITask",
    4096,
    NULL,
    1,
    NULL,
    0
  );

  if (created != pdPASS) {
    Serial.println("LCD and serial task unavailable");
    return;
  }
  Serial.println("Traffic system started");
  Serial.println("N = Night mode");
  Serial.println("D = Disable night override");
}

// Arduino loop task on core 1 of the original dual-core ESP32.
void loop() {
  bool night = isNight();

  switch (state) {
    case GREEN:
      if (night) {
        enter(NIGHT_ON);
      }
      else if (elapsed() > 8000) {
        enter(YELLOW);
      }
      break;

    case YELLOW:
      if (elapsed() > 2000) {
        enter(RED);
      }
      break;

    case RED:
      if (night) {
        enter(NIGHT_ON);
      }
      else if (elapsed() > 8000) {
        enter(GREEN);
      }
      break;

    case NIGHT_ON:
      if (!night) {
        enter(RED);
      }
      else if (elapsed() > 500) {
        enter(NIGHT_OFF);
      }
      break;

    case NIGHT_OFF:
      if (!night) {
        enter(RED);
      }
      else if (elapsed() > 500) {
        enter(NIGHT_ON);
      }
      break;
  }

  delay(1);
}
