
#include "DHTesp.h"

// Sensor and output pins
const int DHT_PIN = 15;
const int GREEN_LED = 18;
const int FAN_LED = 19;
const int RED_LED = 21;
const int BUZZER = 23;

// Temperature limits
const float FAN_ON = 30.0;
const float FAN_OFF = 28.0;

const float ALARM_ON = 40.0;
const float ALARM_OFF = 38.0;

// Timing
const unsigned long SAMPLE_TIME = 2000;
const unsigned long BEEP_TIME = 1000;

DHTesp dhtSensor;

bool fanOn = false;
bool alarmOn = false;
bool sensorFault = false;

unsigned long lastRead = 0;
unsigned long lastBeep = 0;

void setup() {
  Serial.begin(115200);

  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(FAN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  Serial.println("THERMALGUARD STARTED");
}

void loop() {
  unsigned long now = millis();

  // Read sensor every 2 seconds
  if (now - lastRead >= SAMPLE_TIME) {
    lastRead = now;

    TempAndHumidity data =
      dhtSensor.getTempAndHumidity();

    float temperature = data.temperature;
    float humidity = data.humidity;

    sensorFault =
      isnan(temperature) || isnan(humidity);

    if (sensorFault) {

      // Fail-safe response
      fanOn = true;
      alarmOn = true;

    } else {

      // Cooling control with hysteresis
      if (!fanOn && temperature >= FAN_ON) {
        fanOn = true;
      }
      else if (fanOn && temperature <= FAN_OFF) {
        fanOn = false;
      }

      // Critical temperature alarm
      if (!alarmOn && temperature >= ALARM_ON) {
        alarmOn = true;
      }
      else if (alarmOn && temperature <= ALARM_OFF) {
        alarmOn = false;
      }
    }

    // UART / Serial debugging
    Serial.print("Temperature: ");

    if (sensorFault) {
      Serial.print("INVALID");
    } else {
      Serial.print(temperature);
    }

    Serial.print(" C | Humidity: ");
    Serial.print(humidity);

    Serial.print(" % | Cooling: ");
    Serial.print(fanOn ? "ON" : "OFF");

    Serial.print(" | Alarm: ");
    Serial.println(alarmOn ? "ON" : "OFF");
  }

  // Output control
  digitalWrite(FAN_LED, fanOn ? HIGH : LOW);

  digitalWrite(RED_LED, alarmOn ? HIGH : LOW);

  digitalWrite(GREEN_LED,
    (!sensorFault && !fanOn) ? HIGH : LOW);

  // Non-blocking alarm sound
  if (alarmOn) {
    if (now - lastBeep >= BEEP_TIME) {
      tone(BUZZER, 2000, 150);
      lastBeep = now;
    }
  } else {
    noTone(BUZZER);
  }
}
