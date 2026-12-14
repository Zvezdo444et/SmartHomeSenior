#include <EEPROM.h>
#include <SoftwareSerial.h>

SoftwareSerial radio(10, 11);  // TX -> 10 RX -> 11

#define GAS A1
#define WATER A0
const int pirPin = 2;
const int relayPin = A2;
const int buzzPin = 6;

const unsigned long MAIN_INTERVAL = 10;
const unsigned long GAS_INTERVAL = 5000;
const unsigned long WATER_CHECK_INTERVAL = 1000;
const unsigned long GAS_LEVEL_REPORT_INTERVAL = 10000;
const unsigned long GAS_INIT_DELAY = 5000;

unsigned long prevMillis = 0;
unsigned long prevGasMillis = 0;
unsigned long prevBuzzMillis = 0;
unsigned long prevWaterCheckMillis = 0;
unsigned long prevGasLevelMillis = 0;
unsigned long motionTimeout = 0;

int gas_value = 0;
int water_value = 0;
bool hasMotion = false;
bool buzzActive = false;
int buzzCounter = 0;
bool gasInitialized = false;
unsigned long startTime = 0;
int buzzToggles = 0;
unsigned long buzzInterval = 0;

const int thresholdGasAddress = 0;
const int thresholdGasMaxAddress = 2;
const int thresholdWaterMaxAddress = 4;
const int motionTimeAddress = 6;
int thresholdGasMin;
int thresholdGasMax;
int thresholdWaterMax;
int motionTime;
short attempt = 0;
void setup() {
  Serial.begin(9600);
  radio.begin(9600);
  pinMode(pirPin, INPUT);
  pinMode(buzzPin, OUTPUT);
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);

  EEPROM.get(thresholdGasAddress, thresholdGasMin);
  EEPROM.get(thresholdGasMaxAddress, thresholdGasMax);
  EEPROM.get(thresholdWaterMaxAddress, thresholdWaterMax);
  EEPROM.get(motionTimeAddress, motionTime);

  for (int i = 0; i < 10; i++) {
    radio.print("Thresholds,");
    radio.print(thresholdGasMin);
    radio.print(",");
    radio.print(thresholdGasMax);
    radio.print(",");
    radio.print(thresholdWaterMax);
    radio.print(",");
    radio.println(motionTime);

    Serial.println("Sent thresholds. Waiting...");

    startTime = millis();
    while (millis() - startTime < 1000) {
    }
  }
  startTime = millis();
}

void loop() {
  if (radio.available()) {
    String data = radio.readStringUntil('\n');
    Serial.println(data);
    if (data.startsWith("Update")) {
      int firstComma = data.indexOf(',');
      int secondComma = data.indexOf(',', firstComma + 1);

      int id = data.substring(firstComma + 1, secondComma).toInt();
      String values = data.substring(secondComma + 1);

      if (id == 1) {
        int nextComma = values.indexOf(',');
        thresholdGasMin = values.substring(0, nextComma).toInt();
        thresholdGasMax = values.substring(nextComma + 1).toInt();
        EEPROM.put(thresholdGasAddress, thresholdGasMin);
        EEPROM.put(thresholdGasMaxAddress, thresholdGasMax);
        Serial.println("good");
      } else if (id == 2) {
        thresholdWaterMax = values.toInt();
        EEPROM.put(thresholdWaterMaxAddress, thresholdWaterMax);
        Serial.println("good");
      } else if (id == 3) {
        motionTime = values.toInt();
        EEPROM.put(motionTimeAddress, motionTime);
        Serial.println("good");
      }
    }
  }
  unsigned long currentMillis = millis();
  unsigned long elapsedTime = currentMillis - startTime;

  if (currentMillis - prevGasLevelMillis >= GAS_LEVEL_REPORT_INTERVAL) {
    prevGasLevelMillis = currentMillis;
    radio.print("GasLevel,");
    radio.println(gas_value);
  }

  if (currentMillis - prevMillis >= MAIN_INTERVAL) {
    prevMillis = currentMillis;

    hasMotion = digitalRead(pirPin) == HIGH;
    water_value = analogRead(WATER);

    if (hasMotion) {
      motionTimeout = currentMillis + (unsigned long)motionTime * 1000;
    }
    if (currentMillis < motionTimeout) {
      digitalWrite(relayPin, HIGH);
    } else {
      digitalWrite(relayPin, LOW);
    }
  }

  if (currentMillis - prevWaterCheckMillis >= WATER_CHECK_INTERVAL) {
    prevWaterCheckMillis = currentMillis;
    if (water_value > thresholdWaterMax) {
      radio.println("Warning,Water");
      buzzToggles = 10;
      buzzInterval = 200;
      buzzCounter = 0;
      buzzActive = true;
    }
  }

  if (!gasInitialized) {
    if (elapsedTime >= GAS_INIT_DELAY) {
      gasInitialized = true;
      prevGasMillis = currentMillis;
      gas_value = analogRead(GAS);
      Serial.print("Initial Gas: ");
      Serial.println(gas_value);
      radio.print("Data,");
      radio.println(gas_value);
    }
  } else if (currentMillis - prevGasMillis >= GAS_INTERVAL) {
    prevGasMillis = currentMillis;
    gas_value = analogRead(GAS);
    Serial.print("Gas: ");
    Serial.println(gas_value);
    radio.print("Data,");
    radio.println(gas_value);

    if (gas_value > thresholdGasMin && gas_value <= thresholdGasMax) {
      radio.println("Warning,Gas,1");
    } else if (gas_value > thresholdGasMax) {
      radio.println("Warning,Gas,2");
      buzzToggles = 20;
      buzzInterval = 100;
      buzzCounter = 0;
      buzzActive = true;
    }
  }

  if (buzzActive && currentMillis - prevBuzzMillis >= buzzInterval) {
    prevBuzzMillis = currentMillis;
    if (buzzCounter < buzzToggles) {
      bool buzzState = (buzzCounter % 2 == 0);
      digitalWrite(buzzPin, buzzState ? HIGH : LOW);
      buzzCounter++;
    } else {
      buzzActive = false;
      digitalWrite(buzzPin, LOW);
    }
  }
}