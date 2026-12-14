#include <Wire.h>
#include <PCF8574.h>
#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>
#include <SoftwareSerial.h>

String sensorType = "";
int GasValue = 0;
int thresholdGasMin = 0;
int thresholdGasMax = 0;
int thresholdWaterMax = 0;
int motionTime = -1;
int currentParameter = 0;

// (480 x 320)
MCUFRIEND_kbv tft;


PCF8574 expander(0x20);

SoftwareSerial radio(11, 12);  // TX -> 11, RX -> 12

const int buzzPin = 10;
unsigned long prevBuzzMillis = 0;
bool buzzActive = false;
int buzzCounter = 0;
int buzzToggles = 0;
unsigned long buzzInterval = 0;


void drawBatteryIcon(int level);
void reads();
void buzzz();
bool ReadButton();
void start_page();
void menu_page();
void gas_page();
void motion_page();
void water_page();
void warning_page();
void confirm_page();
void updateThresholdDisplay();
void updateMotionTimeDisplay();
void updateWaterThresholdDisplay();
void updateStart_page();
// Пины для энкодера
#define ENCODER_A 1
#define ENCODER_B 0
#define BUTTON_PIN 2

// Переменные для управления страницами
uint8_t lastInputData = 0xFF;  // Начальное состояние (все пины HIGH)
bool startPage = false;
bool menuPage = false;
bool gasPage = false;
bool confirmPage = false;
bool successPage = false;
bool motionPage = false;
bool waterPage = false;

bool warningPage = false;
unsigned long successStartTime = 0;
unsigned long warningStartTime = 0;
uint16_t currentNum = 1;
unsigned long lastUpdateTime = 0;
const unsigned long updateInterval = 10000;

void setup(void) {
  Serial.begin(9600);
  radio.begin(9600);
  uint16_t ID = tft.readID();
  tft.begin(ID);
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(7);
  tft.setCursor(30, 100);
  tft.setTextColor(TFT_WHITE);
  tft.print("Initialize");
    tft.setTextColor(TFT_ORANGE);
  tft.setTextSize(3);
  tft.setCursor(0, 210);
  tft.print(" If this message is        displayed for more than   20 seconds, reconnect the second module.");
  while (motionTime == -1) {

    if (radio.available()) {
      String data = radio.readStringUntil('\n');
      Serial.println(data);
      if (data.startsWith("Thresholds,")) {
        int values[4];
        int index = 0;
        int start = 11;  // Длина "Thresholds,"

        for (int i = start; i <= data.length() && index < 4; i++) {
          if (i == data.length() || data[i] == ',') {
            values[index++] = data.substring(start, i).toInt();
            start = i + 1;
          }
        }

        if (index == 4) {
          thresholdGasMin = values[0];
          thresholdGasMax = values[1];
          thresholdWaterMax = values[2];
          motionTime = values[3];

          Serial.print("Получены параметры: ");
          Serial.print(thresholdGasMin);
          Serial.print(", ");
          Serial.print(thresholdGasMax);
          Serial.print(", ");
          Serial.print(thresholdWaterMax);
          Serial.print(", ");
          Serial.println(motionTime);
        }
      }
    }
  }

  Wire.begin();
  expander.begin();
  expander.write8(0xFF);
  lastInputData = expander.read8();


  start_page();
  startPage = true;
}

void loop() {

  if (startPage) {

    reads();
    unsigned long currMillis = millis();
    if (currMillis - lastUpdateTime >= updateInterval) {
      updateStart_page();
      lastUpdateTime = currMillis;
    }
    if (buzzActive) {
      unsigned long currentMillis = millis();

      if (buzzActive && currentMillis - prevBuzzMillis >= buzzInterval) {
        prevBuzzMillis = currentMillis;
        if (buzzCounter < buzzToggles) {
          bool buzzState = (buzzCounter % 2 == 0);
          if (buzzState)
            analogWrite(buzzPin, 255);
          else
            analogWrite(buzzPin, 0);
          if (buzzCounter == 1)
            updateStart_page();
          buzzCounter++;
        } else {
          buzzActive = false;
          analogWrite(buzzPin, 0);
          updateStart_page();
          sensorType = "";
        }
      }
    }
    bool button = ReadButton();

    if (button && startPage) {
      startPage = false;
      warningPage = true;
      warningStartTime = millis();  // Устанавливаем начальное время
      warning_page();
    }
  }

  if (warningPage) {
    reads();
    if (buzzActive) {
      unsigned long currentMillis = millis();
      if (buzzActive && currentMillis - prevBuzzMillis >= buzzInterval) {

        prevBuzzMillis = currentMillis;
        if (buzzCounter < buzzToggles) {
          bool buzzState = (buzzCounter % 2 == 0);
          if (buzzState)
            analogWrite(buzzPin, 255);
          else
            analogWrite(buzzPin, 0);
          buzzCounter++;
        } else {
          buzzActive = false;
          analogWrite(buzzPin, 0);
        }
      }
    }
    bool button = ReadButton();
    if (button || (millis() - warningStartTime >= 3000)) {
      warningPage = false;
      menuPage = true;
      currentNum = 1;
      menu_page();
    }
  }

  if (menuPage) {
    reads();
    if (buzzActive) {
      unsigned long currentMillis = millis();
      if (buzzActive && currentMillis - prevBuzzMillis >= buzzInterval) {

        prevBuzzMillis = currentMillis;
        if (buzzCounter < buzzToggles) {
          bool buzzState = (buzzCounter % 2 == 0);
          if (buzzState)
            analogWrite(buzzPin, 255);
          else
            analogWrite(buzzPin, 0);
          buzzCounter++;
        } else {
          buzzActive = false;
          analogWrite(buzzPin, 0);
        }
      }
    }
    static uint32_t lastEncoderTime = 0;
    uint8_t inputData = expander.read8();
    uint8_t currentClk = (inputData >> ENCODER_A) & 1;
    uint8_t lastClk = (lastInputData >> ENCODER_A) & 1;
    static bool buttonPressed = false;
    uint8_t buttonState = (inputData >> BUTTON_PIN) & 1;
    if (buttonState == 0) {
      if (!buttonPressed) {
        buttonPressed = true;
        Serial.println("Button pressed");
      }
    } else {
      buttonPressed = false;
    }
    if (currentClk != lastClk) {
      if (millis() - lastEncoderTime > 50) {
        char direction = '0';
        uint8_t dtState = (inputData >> ENCODER_B) & 1;
        if (dtState != currentClk) {
          direction = 'r';
        } else {
          direction = 'l';
        }
        Serial.println(direction);
        if (direction == 'r') {
          if (currentNum == 4)
            currentNum = 1;
          else
            currentNum++;
        } else if (direction == 'l') {
          if (currentNum == 1)
            currentNum = 4;
          else
            currentNum--;
        }
        tft.setTextSize(4);
        tft.setCursor(100, 80);
        if (currentNum == 1) tft.setTextColor(TFT_YELLOW);
        else tft.setTextColor(TFT_WHITE);
        tft.print("Gas sensor");
        tft.setCursor(100, 140);
        if (currentNum == 2) tft.setTextColor(TFT_YELLOW);
        else tft.setTextColor(TFT_WHITE);
        tft.print("Motion sensor");
        tft.setCursor(100, 200);
        if (currentNum == 3) tft.setTextColor(TFT_YELLOW);
        else tft.setTextColor(TFT_WHITE);
        tft.print("Water sensor");
        tft.setCursor(100, 260);
        if (currentNum == 4) tft.setTextColor(TFT_YELLOW);
        else tft.setTextColor(TFT_WHITE);
        tft.print("Return");
        lastEncoderTime = millis();
        lastInputData = inputData;
      }
    }
    if (buttonPressed) {
      if (currentNum == 1) {
        currentParameter = 0;
        menuPage = false;
        gasPage = true;
        gas_page();
      } else if (currentNum == 2) {
        currentParameter = 1;
        menuPage = false;
        motionPage = true;
        motion_page();
      } else if (currentNum == 3) {
        currentParameter = 2;
        menuPage = false;
        waterPage = true;
        water_page();
      } else if (currentNum == 4) {
        menuPage = false;
        startPage = true;
        start_page();
      }
      buttonPressed = false;
    }
    lastInputData = inputData;
  }

  if (gasPage) {
    reads();
    if (buzzActive) {
      unsigned long currentMillis = millis();
      if (buzzActive && currentMillis - prevBuzzMillis >= buzzInterval) {

        prevBuzzMillis = currentMillis;
        if (buzzCounter < buzzToggles) {
          bool buzzState = (buzzCounter % 2 == 0);
          if (buzzState)
            analogWrite(buzzPin, 255);
          else
            analogWrite(buzzPin, 0);
          buzzCounter++;
        } else {
          buzzActive = false;
          analogWrite(buzzPin, 0);
        }
      }
    }
    static uint32_t lastEncoderTime = 0;
    static uint8_t lastClkState = 1;
    uint8_t inputData = expander.read8();
    uint8_t currentClk = (inputData >> ENCODER_A) & 1;
    uint8_t currentDt = (inputData >> ENCODER_B) & 1;
    static bool buttonPressed = false;
    uint8_t buttonState = (inputData >> BUTTON_PIN) & 1;

    if (buttonState == 0) {
      if (!buttonPressed) {
        buttonPressed = true;
        Serial.println("Button pressed");
      }
    } else {
      buttonPressed = false;
    }

    if (currentClk != lastClkState && currentClk == 0) {
      if (millis() - lastEncoderTime > 50) {
        if (currentDt == 1) {
          thresholdGasMin += 10;
          thresholdGasMax = thresholdGasMin + 15;
          updateThresholdDisplay();
        } else {
          thresholdGasMin -= 10;
          if (thresholdGasMin < 0) thresholdGasMin = 0;
          thresholdGasMax = thresholdGasMin + 15;
          updateThresholdDisplay();
        }
        lastEncoderTime = millis();
      }
    }
    if (buttonPressed) {
      gasPage = false;
      confirmPage = true;
      buttonPressed = false;
      currentNum = 1;
      confirm_page();
    }
    lastClkState = currentClk;
  }

  if (motionPage) {
    reads();
    if (buzzActive) {
      unsigned long currentMillis = millis();
      if (buzzActive && currentMillis - prevBuzzMillis >= buzzInterval) {

        prevBuzzMillis = currentMillis;
        if (buzzCounter < buzzToggles) {
          bool buzzState = (buzzCounter % 2 == 0);
          if (buzzState)
            analogWrite(buzzPin, 255);
          else
            analogWrite(buzzPin, 0);
          buzzCounter++;
        } else {
          buzzActive = false;
          analogWrite(buzzPin, 0);
        }
      }
    }
    static uint32_t lastEncoderTime = 0;
    static uint8_t lastClkState = 1;
    uint8_t inputData = expander.read8();
    uint8_t currentClk = (inputData >> ENCODER_A) & 1;
    uint8_t currentDt = (inputData >> ENCODER_B) & 1;
    static bool buttonPressed = false;
    uint8_t buttonState = (inputData >> BUTTON_PIN) & 1;

    if (buttonState == 0) {
      if (!buttonPressed) {
        buttonPressed = true;
        Serial.println("Button pressed");
      }
    } else {
      buttonPressed = false;
    }

    if (currentClk != lastClkState && currentClk == 0) {
      if (millis() - lastEncoderTime > 50) {
        if (currentDt == 1) {
          motionTime += 5;
          if (motionTime > 1000) motionTime -= 5;
          updateMotionTimeDisplay();
        } else {
          motionTime -= 5;
          if (motionTime < 0) motionTime = 0;
          updateMotionTimeDisplay();
        }
        lastEncoderTime = millis();
      }
    }
    if (buttonPressed) {
      motionPage = false;
      confirmPage = true;
      buttonPressed = false;
      currentNum = 1;
      confirm_page();
    }
    lastClkState = currentClk;
  }

  if (waterPage) {
    reads();
    if (buzzActive) {
      unsigned long currentMillis = millis();
      if (buzzActive && currentMillis - prevBuzzMillis >= buzzInterval) {

        prevBuzzMillis = currentMillis;
        if (buzzCounter < buzzToggles) {
          bool buzzState = (buzzCounter % 2 == 0);
          if (buzzState)
            analogWrite(buzzPin, 255);
          else
            analogWrite(buzzPin, 0);
          buzzCounter++;
        } else {
          buzzActive = false;
          analogWrite(buzzPin, 0);
        }
      }
    }
    static uint32_t lastEncoderTime = 0;
    static uint8_t lastClkState = 1;
    uint8_t inputData = expander.read8();
    uint8_t currentClk = (inputData >> ENCODER_A) & 1;
    uint8_t currentDt = (inputData >> ENCODER_B) & 1;
    static bool buttonPressed = false;
    uint8_t buttonState = (inputData >> BUTTON_PIN) & 1;

    if (buttonState == 0) {
      if (!buttonPressed) {
        buttonPressed = true;
        Serial.println("Button pressed");
      }
    } else {
      buttonPressed = false;
    }

    if (currentClk != lastClkState && currentClk == 0) {
      if (millis() - lastEncoderTime > 50) {
        if (currentDt == 1) {
          thresholdWaterMax += 10;
          if (thresholdWaterMax > 600) thresholdWaterMax -= 10;
          updateWaterThresholdDisplay();
        } else {
          thresholdWaterMax -= 10;
          if (thresholdWaterMax < 0) thresholdWaterMax = 0;
          updateWaterThresholdDisplay();
        }
        lastEncoderTime = millis();
      }
    }
    if (buttonPressed) {
      waterPage = false;
      confirmPage = true;
      buttonPressed = false;
      currentNum = 1;
      confirm_page();
    }
    lastClkState = currentClk;
  }

  if (confirmPage) {
    reads();
    if (buzzActive) {
      unsigned long currentMillis = millis();
      if (buzzActive && currentMillis - prevBuzzMillis >= buzzInterval) {

        prevBuzzMillis = currentMillis;
        if (buzzCounter < buzzToggles) {
          bool buzzState = (buzzCounter % 2 == 0);
          if (buzzState)
            analogWrite(buzzPin, 255);
          else
            analogWrite(buzzPin, 0);
          buzzCounter++;
        } else {
          buzzActive = false;
          analogWrite(buzzPin, 0);
        }
      }
    }
    static uint32_t lastEncoderTime = 0;
    uint8_t inputData = expander.read8();
    uint8_t currentClk = (inputData >> ENCODER_A) & 1;
    uint8_t lastClk = (lastInputData >> ENCODER_A) & 1;
    static bool buttonPressed = false;
    uint8_t buttonState = (inputData >> BUTTON_PIN) & 1;
    if (buttonState == 0) {
      if (!buttonPressed) {
        buttonPressed = true;
        Serial.println("Button pressed");
      }
    } else {
      buttonPressed = false;
    }
    if (currentClk != lastClk) {
      if (millis() - lastEncoderTime > 50) {
        char direction = '0';
        uint8_t dtState = (inputData >> ENCODER_B) & 1;
        if (dtState != currentClk) {
          direction = 'r';
        } else {
          direction = 'l';
        }
        Serial.println(direction);
        if (direction == 'r') {
          if (currentNum == 2)
            currentNum = 1;
          else
            currentNum++;
        } else if (direction == 'l') {
          if (currentNum == 1)
            currentNum = 2;
          else
            currentNum--;
        }
        if (currentNum == 1 && direction != '0') {
          tft.setTextSize(10);
          tft.setTextColor(TFT_YELLOW);
          tft.setCursor(40, 120);
          tft.print("Yes");
          tft.setTextColor(TFT_WHITE);
          tft.setCursor(320, 120);
          tft.print("No");
        } else if (currentNum == 2 && direction != '0') {
          tft.setTextSize(10);
          tft.setTextColor(TFT_WHITE);
          tft.setCursor(40, 120);
          tft.print("Yes");
          tft.setTextColor(TFT_YELLOW);
          tft.setCursor(320, 120);
          tft.print("No");
        }
        lastEncoderTime = millis();
        lastInputData = inputData;
      }
    }
    if (buttonPressed && currentNum == 1) {
      if (currentParameter == 0) {
        radio.print("Update,1,");
        radio.print(thresholdGasMin);
        radio.print(",");
        radio.println(thresholdGasMax);
      } else if (currentParameter == 1) {
        radio.print("Update,3,");
        radio.println(motionTime);
      } else if (currentParameter == 2) {
        radio.print("Update,2,");
        radio.println(thresholdWaterMax);
      }
      tft.fillScreen(TFT_BLACK);
      tft.setTextSize(10);
      tft.setCursor(40, 100);
      tft.print("Success");
      successStartTime = millis();
      successPage = true;
      confirmPage = false;
      buttonPressed = false;
    } else if (buttonPressed && currentNum == 2) {
      confirmPage = false;
      startPage = true;
      buttonPressed = false;
      currentNum = 1;
      start_page();
    }
    lastInputData = inputData;
  }

  if (successPage) {
    reads();
    if (buzzActive) {
      unsigned long currentMillis = millis();
      if (buzzActive && currentMillis - prevBuzzMillis >= buzzInterval) {

        prevBuzzMillis = currentMillis;
        if (buzzCounter < buzzToggles) {
          bool buzzState = (buzzCounter % 2 == 0);
          if (buzzState)
            analogWrite(buzzPin, 255);
          else
            analogWrite(buzzPin, 0);
          buzzCounter++;
        } else {
          buzzActive = false;
          analogWrite(buzzPin, 0);
        }
      }
    }
    if (millis() - successStartTime >= 3000) {
      successPage = false;
      startPage = true;
      start_page();
    }
    delay(1);
    return;
  }


  delay(1);
}

void reads() {
  if (!buzzActive) {
    sensorType = "";
    if (radio.available()) {
      String data = radio.readStringUntil('\n');
      if (data.startsWith("Data,")) {
        int commaIndex = data.indexOf(',');
        if (commaIndex != -1 && commaIndex + 1 < data.length()) {
          GasValue = data.substring(commaIndex + 1).toInt();
        }
      }
      if (data.startsWith("Warning")) {
        int firstComma = data.indexOf(',');
        int secondComma = data.indexOf(',', firstComma + 1);

        sensorType = "";
        String value = "";

        if (firstComma != -1) {
          sensorType = data.substring(firstComma + 1, secondComma);
          sensorType.trim();
          if (secondComma != -1) {
            value = data.substring(secondComma + 1);
            value.trim();
          }
        }
        if (sensorType == "Gas") {
          if (value == "1") {
            buzzToggles = 2;
            buzzInterval = 50;
            buzzCounter = 0;
            buzzActive = true;
          } else if (value == "2") {
            buzzToggles = 20;
            buzzInterval = 100;
            buzzCounter = 0;
            buzzActive = true;
          }
        } else if (sensorType == "Water") {
          buzzToggles = 10;
          buzzInterval = 200;
          buzzCounter = 0;
          buzzActive = true;
        }
      }
    }
  }
}

void updateThresholdDisplay() {
  tft.fillRect(40, 110, 440, 180, TFT_BLACK);
  tft.setTextSize(6);
  tft.setCursor(40, 110);
  tft.print("from:");
  tft.setCursor(300, 110);
  tft.print(thresholdGasMin);
  tft.setCursor(40, 180);
  tft.print("to:");
  tft.setCursor(300, 180);
  tft.print(thresholdGasMax);
}

void updateMotionTimeDisplay() {
  tft.fillRect(40, 110, 440, 300, TFT_BLACK);
  tft.setTextSize(6);
  tft.setCursor(40, 110);
  tft.print("Motion Time: ");
  tft.setCursor(40, 180);
  tft.print(motionTime);
  tft.print(" s");
}

void updateWaterThresholdDisplay() {
  tft.fillRect(0, 110, 440, 300, TFT_BLACK);
  tft.setTextSize(6);
  tft.setCursor(40, 110);
  tft.print("Max: ");
  tft.print(thresholdWaterMax);
}

void gas_page() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(3);
  tft.setCursor(0, 0);
  tft.print("The response thresholds   are being adjusted");

  tft.setTextSize(6);
  tft.setCursor(40, 110);
  tft.print("from:");
  tft.setCursor(300, 110);
  tft.print(thresholdGasMin);
  tft.setCursor(40, 180);
  tft.print("to:");
  tft.setCursor(300, 180);
  tft.print(thresholdGasMax);
}

void motion_page() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(3);
  tft.setCursor(0, 0);
  tft.print("The response thresholds   are being adjusted");

  tft.setTextSize(6);
  tft.setCursor(40, 110);
  tft.print("Motion Time: ");
  tft.setCursor(40, 180);
  tft.print(motionTime);
  tft.print(" s");
}

void water_page() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(3);
  tft.setCursor(0, 0);
  tft.print("The response thresholds   are being adjusted");

  tft.setTextSize(6);
  tft.setCursor(40, 110);
  tft.print("Max: ");
  tft.print(thresholdWaterMax);
}

void warning_page() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_RED);
  tft.setTextSize(4);
  tft.setCursor(10, 10);
  tft.print("Change only if you");
  tft.setCursor(60, 60);
  tft.print("know what you're");
  tft.setCursor(180, 110);
  tft.print("doing!");
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(5);
  tft.setCursor(0, 230);
  tft.print("Press button to continue");
}

void confirm_page() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(3);
  tft.setCursor(0, 0);
  tft.print("Are you sure you want to save the changes?");

  tft.setTextSize(10);
  tft.setTextColor(TFT_YELLOW);
  tft.setCursor(40, 120);
  tft.print("Yes");
  tft.setTextColor(TFT_WHITE);
  tft.setCursor(320, 120);
  tft.print("No");
}

bool ReadButton() {
  uint8_t inputData = expander.read8();
  uint8_t currentClkState = (inputData >> ENCODER_A) & 1;
  uint8_t lastClkState = (lastInputData >> ENCODER_A) & 1;
  static bool buttonPressed = false;
  uint8_t buttonState = (inputData >> BUTTON_PIN) & 1;

  if (buttonState == 0) {
    if (!buttonPressed) {
      buttonPressed = true;
      Serial.println("Button pressed");
    }
  } else {
    buttonPressed = false;
  }

  lastInputData = inputData;
  return buttonPressed;
}

void menu_page() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 0);
  tft.print("Choose what you want to configure");

  tft.setTextSize(4);
  tft.setCursor(100, 80);
  if (currentNum == 1) tft.setTextColor(TFT_YELLOW);
  else tft.setTextColor(TFT_WHITE);
  tft.print("Gas sensor");
  tft.setCursor(100, 140);
  if (currentNum == 2) tft.setTextColor(TFT_YELLOW);
  else tft.setTextColor(TFT_WHITE);
  tft.print("Motion sensor");
  tft.setCursor(100, 200);
  if (currentNum == 3) tft.setTextColor(TFT_YELLOW);
  else tft.setTextColor(TFT_WHITE);
  tft.print("Water sensor");
  tft.setCursor(100, 260);
  if (currentNum == 4) tft.setTextColor(TFT_YELLOW);
  else tft.setTextColor(TFT_WHITE);
  tft.print("Return");
}

void start_page() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(4);
  tft.setCursor(10,20);
  tft.print("System: DisActive");
  tft.setCursor(10, 100);
  tft.print("Gas Level: ");
  tft.print(GasValue);
  tft.setTextSize(2);
  tft.setCursor(10, 280);
  tft.print("Press encoder button to setup");
}
void updateStart_page() {
  tft.fillRect(0, 20, 480, 180, TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(4);
  tft.setCursor(10, 100);
  tft.print("Gas Level: ");
  tft.print(GasValue);
  tft.setCursor(10,20);
  if(GasValue == 0)
  tft.print("System: DisActive");
  if (GasValue > 0)
    tft.print("System: Active");
  if (GasValue >= thresholdGasMin && GasValue < thresholdGasMax) {
    tft.setTextColor(TFT_RED);
    tft.setCursor(10, 140);
    tft.print("The value is close to the limit!");
  } else if (GasValue >= thresholdGasMax) {
    tft.setTextColor(TFT_RED);
    tft.setCursor(10, 140);
    tft.print("Alarm!! Gas         Detected!!!");
  } else if (sensorType == "Water") {
    tft.setTextColor(TFT_RED);
    tft.setCursor(10, 140);
    tft.print("Alarm!! WATER       Detected!!!");
  }
}