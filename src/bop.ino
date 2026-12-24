#include "api/Common.h"
#include <Arduino.h>

#define BUZZER_PIN A0
#define NUM_SLIDER_LEDS 5
#define BUTTON_PIN 14
#define GAS_SENSOR_PIN A1
#define RELAY_PIN A2
#define RIGHT_EYE_PIN A5
#define LEFT_EYE_PIN A4

const uint8_t sliderLedPins[] = {1, 0, 3, 2, 4};

int currentReading = 0;        // current sensor reading (raw analog out)
float currentBAC = 0;          // current extrapolated blood alcohol content
float drunkThreshold = 0.15;   // BAC at which power will turn on
float attemptThreshold = 0.02; // BAC which will register as an attempt
int minScale = 0;              // baseline sensor reading
int maxScale = 1023;           // maximum sensor reading
int power = 0;                 // is power on
int consecutiveAttempts =
    0; // how many readings in a row have been above zero but below threshold
int consecutiveNegatives = 0; // how many times in a row BAC has been negative

// eye blink setup
enum BlinkState { WAITING, CLOSED, DOUBLE_BLINK_PAUSE };
BlinkState blinkState = WAITING;
unsigned long stateStarted;
unsigned long nextBlink;

// converts parts per million alcohol to blood alcohol content
float PPMtoBAC(float PPM) { return .003825 * PPM - .003319; }

// convert raw sensor input to parts per million alcohol per the sensor spec
int sensorToPpm(int minScale, int maxScale, int input) {
  if (minScale == maxScale)
    return 0; // Avoid division by zero

  return int(trunc(10.0f + (input - minScale) * (500.0f - 10.0f) /
                               (maxScale - minScale)));
}

// take 20 samples 100ms apart and returns upper 99.7% confidence value
int takeSensorBaseline(int pin) {
  const int sampleCount = 30;
  float readings[sampleCount];
  float sum = 0.0f;

  for (int i = 0; i < sampleCount; i++) {
    readings[i] = analogRead(pin);
    sum += readings[i];

    if (i < sampleCount - 1) {
      delay(100);
    }
  }

  float mean = sum / sampleCount;
  float squaredDifferences = 0.0f;

  for (int i = 0; i < sampleCount; i++) {
    float difference = readings[i] - mean;
    squaredDifferences += difference * difference;
  }

  // Population standard deviation: divide by N.
  float standardDeviation = sqrt(squaredDifferences / sampleCount);

  return int(trunc(mean + 3.0f * standardDeviation));
}

// play success tone
void successTone() {
  tone(BUZZER_PIN, 659, 120);
  delay(150);                 // E5
  tone(BUZZER_PIN, 988, 250); // B5
}

// play ready tone
void readyTone() {
  tone(BUZZER_PIN, 523, 120);
  delay(150); // C5
  tone(BUZZER_PIN, 659, 120);
  delay(150);                 // E5
  tone(BUZZER_PIN, 784, 220); // G5
}

// play startup tone
void startupTone() {
  tone(BUZZER_PIN, 440, 100);
  delay(180); // A4
  tone(BUZZER_PIN, 523, 100);
  delay(180); // C5
}

// play failure tone
void failedTone() {
  tone(BUZZER_PIN, 330, 180);
  delay(220);                 // E4
  tone(BUZZER_PIN, 262, 300); // C4
}

// increments teeth scrolling progress
void cycleLed() {
  static uint8_t current = 0;

  // Turn all LEDs off
  for (uint8_t i = 0; i < NUM_SLIDER_LEDS; i++) {
    digitalWrite(sliderLedPins[i], LOW);
  }

  // Turn on the next LED
  digitalWrite(sliderLedPins[current], HIGH);
  current = (current + 1) % NUM_SLIDER_LEDS;
}

// sets teeth linear progress
void updateProgressBar(float min, float max, float pos) {
  if (max <= min) {
    // Invalid or empty range: turn all LEDs off.
    for (uint8_t i = 0; i < 5; i++) {
      digitalWrite(sliderLedPins[i], LOW);
    }
    return;
  }

  // Clamp pos to the scale, then convert it to a whole number of LEDs.
  float progress = (pos - min) / (max - min);
  progress = constrain(progress, 0.0f, 1.0f);
  uint8_t litCount = (uint8_t)(progress * 5);

  // Ensure the top of the scale lights every LED.
  if (pos >= max) {
    litCount = 5;
  }

  for (uint8_t i = 0; i < 5; i++) {
    digitalWrite(sliderLedPins[i], (i < litCount) ? HIGH : LOW);
  }
}

// eye blink functions
void scheduleBlink() {
  nextBlink = millis() + random(2500, 6001); // 2.5–6 seconds
}

// Call this once every loop()
void updateEyes() {
  unsigned long now = millis();

  switch (blinkState) {
  case WAITING:
    if ((long)(now - nextBlink) >= 0) {
      analogWrite(RIGHT_EYE_PIN, 0);
      analogWrite(LEFT_EYE_PIN, 0);
      stateStarted = now;
      blinkState = CLOSED;
    }
    break;

  case CLOSED:
    if (now - stateStarted >= 250) {
      analogWrite(RIGHT_EYE_PIN, 300);
      analogWrite(LEFT_EYE_PIN, 300);

      if (random(100) < 20) { // 20% chance of a double blink
        stateStarted = now;
        blinkState = DOUBLE_BLINK_PAUSE;
      } else {
        scheduleBlink();
        blinkState = WAITING;
      }
    }
    break;

  case DOUBLE_BLINK_PAUSE:
    if (now - stateStarted >= 250) {
      analogWrite(RIGHT_EYE_PIN, 0);
      analogWrite(LEFT_EYE_PIN, 0);
      stateStarted = now;
      blinkState = CLOSED;
    }
    break;
  }
}

void setup() {
  startupTone();

  // Initialize pins
  pinMode(GAS_SENSOR_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(RIGHT_EYE_PIN, OUTPUT);
  pinMode(LEFT_EYE_PIN, OUTPUT);

  for (int i = 0; i < NUM_SLIDER_LEDS; i++) {
    pinMode(sliderLedPins[i], OUTPUT);
    digitalWrite(sliderLedPins[i], LOW);
  }

  // Initialize serial
  Serial.begin(9600);
  Serial.println("Taking gas sensor baseline...");

  // get baseline sensor reading
  minScale = takeSensorBaseline(GAS_SENSOR_PIN);
  Serial.print("Gas sensor baseline: ");
  Serial.println(minScale);

  // turn eyes on
  analogWrite(RIGHT_EYE_PIN, 300);
  analogWrite(LEFT_EYE_PIN, 300);
  // start blinking
  // randomSeed(analogRead(A1));
  // scheduleBlink();

  // turn relay off
  digitalWrite(RELAY_PIN, LOW);

  readyTone();
}

void loop() {
  // get gas sensor reading
  currentReading = analogRead(GAS_SENSOR_PIN);
  currentBAC = PPMtoBAC(sensorToPpm(minScale, maxScale, currentReading));

  // output for debugging
  Serial.print("Gas sensor reading: ");
  Serial.println(currentReading);
  Serial.print("BAC: ");
  Serial.println(currentBAC);

  // updateEyes(); // blink

  // check if reading is high enough
  if (currentBAC > drunkThreshold && power == 0) {
    successTone();

    // turn relay on
    digitalWrite(RELAY_PIN, HIGH);
    power = 1;
    Serial.println("Congratulations, you are drunk!");
    Serial.println("Access granted");

    // power down teeth
    for (int i = 0; i < NUM_SLIDER_LEDS; i++) {
      pinMode(sliderLedPins[i], OUTPUT);
      digitalWrite(sliderLedPins[i], LOW);
    }
  }

  // show scrolling teeth or progress bar, depending
  if (power == 0) {
    if (currentBAC >= attemptThreshold && currentBAC <= drunkThreshold) {
      updateProgressBar(0, drunkThreshold, currentBAC);
      consecutiveAttempts = consecutiveAttempts + 1;
      consecutiveNegatives = 0;
      if (consecutiveAttempts >= 20) {
        // reading has been over .02 for 5 seconds
        // likely change in system conditions, adjust baseline
        minScale = minScale + 5;
        Serial.print("Adjusted gas sensor baseline to ");
        Serial.println(minScale);
        consecutiveAttempts = 0;
      }
    } else if (currentBAC < (attemptThreshold * -1)) {
      consecutiveNegatives = consecutiveNegatives + 1;
      if (consecutiveNegatives >= 20) {
        // reading has been negative for 5 seconds
        // likely change in system conditions, adjust baseline
        minScale = minScale - 5;
        Serial.print("Adjusted gas sensor baseline to ");
        Serial.println(minScale);
        consecutiveNegatives = 0;
      }
    } else {
      cycleLed();
      if (consecutiveAttempts >= 4) {
        // user was likely breathing on it
        failedTone();
      }
      consecutiveAttempts = 0;
      consecutiveNegatives = 0;
    }
    delay(250);
  } else {
    delay(2000);
  }
}
