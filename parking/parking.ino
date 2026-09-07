#include <Modulino.h>
#include "thingProperties.h"
#include <ArduinoGraphics.h>
#include <Arduino_LED_Matrix.h>
#include <Arduino_CloudConnectionFeedback.h>

// Create object instances
ArduinoLEDMatrix matrix;
ModulinoPixels leds;
ModulinoDistance distance;
ModulinoBuzzer buzzer;

// LED settings
int brightness = 0;
int ledCount = 0;

// Buzzer timing
unsigned long lastBeep = 0;
int beepInterval = 1000;

// Continuous tone timing
bool continuousTone = false;
unsigned long lastContinuousTone = 0;

// Matrix timing
unsigned long lastMatrixUpdate = 0;

void setup() {
  Serial.begin(9600);
  delay(1500);

  matrix.begin();

  // Set up Arduino Cloud
  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  waitForArduinoCloudConnection(matrix);
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();

  // Start Modulino devices
  Modulino.begin();
  distance.begin();
  leds.begin();
  buzzer.begin();
}

void loop() {
  ArduinoCloud.update();

  // --------------------------------
  // DISTANCE SENSOR
  // --------------------------------
  if (distance.available()) {

    dist = distance.get();

    Serial.println(dist);

    // --------------------------------
    // LED MATRIX - distance in cm
    // --------------------------------
    if (millis() - lastMatrixUpdate >= 100) {

      int distanceCm = dist / 10;

      matrix.clear();

      matrix.beginDraw();
      matrix.background(0x000000);
      matrix.stroke(0xFFFFFF);
      matrix.textFont(Font_4x6);

      if (distanceCm < 10) {
        matrix.beginText(4, 1, 0xFFFFFF);
      } else {
        matrix.beginText(2, 1, 0xFFFFFF);
      }

      matrix.print(distanceCm);
      matrix.endText();
      matrix.endDraw();

      lastMatrixUpdate = millis();
    }

    // --------------------------------
    // HAND DETECTION
    // --------------------------------
    if (dist > 0 && dist <= 500) {

      // --------------------------------
      // BRIGHTNESS
      // 500 mm = dim
      // 50 mm = maximum brightness
      // --------------------------------
      if (dist <= 50) {
        brightness = 50;
      } else {
        brightness = map(dist, 50, 500, 50, 5);
      }

      // --------------------------------
      // NUMBER OF LEDs
      //
      // 500 mm = 1 LED
      // 50 mm  = 8 LEDs
      // --------------------------------
      if (dist <= 50) {
        ledCount = 8;
      } else {
        ledCount = map(dist, 50, 500, 8, 1);
      }

      ledCount = constrain(ledCount, 1, 8);

      // --------------------------------
      // BUZZER
      // --------------------------------
      if (dist <= 50) {

        // 5 cm or closer = continuous tone
        if (!continuousTone ||
            millis() - lastContinuousTone >= 1500) {

          buzzer.tone(1000, 2000);

          continuousTone = true;
          lastContinuousTone = millis();
        }

      } else {

        // Leaving the <= 5 cm zone
        if (continuousTone) {
          buzzer.noTone();
          continuousTone = false;
          lastBeep = millis();
        }

        // 50–500 mm:
        // closer = faster beeping
        beepInterval = map(dist, 50, 500, 120, 1000);

        if (millis() - lastBeep >= beepInterval) {
          buzzer.tone(1000, 50);
          lastBeep = millis();
        }
      }

    } else {

      // Hand farther than 500 mm
      brightness = 0;
      ledCount = 0;

      buzzer.noTone();
      continuousTone = false;
    }

  } else {

    // --------------------------------
    // NO FRESH DISTANCE MEASUREMENT
    // --------------------------------
    dist = 0;
    brightness = 0;
    ledCount = 0;

    buzzer.noTone();
    continuousTone = false;

    // Show 0 on matrix
    if (millis() - lastMatrixUpdate >= 100) {

      matrix.clear();

      matrix.beginDraw();
      matrix.background(0x000000);
      matrix.stroke(0xFFFFFF);
      matrix.textFont(Font_4x6);

      matrix.beginText(4, 1, 0xFFFFFF);
      matrix.print(0);
      matrix.endText();

      matrix.endDraw();

      lastMatrixUpdate = millis();
    }
  }

  // --------------------------------
  // MODULINO PIXELS / CLOUD
  // --------------------------------
  if (lightSwitch == true) {

    uint8_t r, g, b;
    color.getValue().getRGB(r, g, b);

    ModulinoColor newColor(r, g, b);

    // LEDs turn on from left to right
    for (int i = 0; i < 8; i++) {

      if (i < ledCount) {
        leds.set(i, newColor, brightness);
      } else {
        leds.clear(i);
      }
    }

  } else {

    leds.clear();
  }

  leds.show();
}

void onColorChange() {}

void onLightSwitchChange() {}