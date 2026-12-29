/*
  Noise traffic light for a classroom, an office or a bar.

  Shows green, yellow or red. It looks at the average of the last minute, so a
  dropped book doesn't turn it red, and it doesn't flicker between two colours.

  You need:
  - a sound level sensor that gives you dB(A). This sketch fits analog sensors
    with 50 dB per volt, such as the Gravity sound level meter (SEN0232).
    For another sensor, change readLevel().
  - three LEDs with resistors on pins 9, 10 and 11
*/
#include <SoundExposure.h>

const int SENSOR = A0;
const int GREEN_LED = 9;
const int YELLOW_LED = 10;
const int RED_LED = 11;

const float VOLTS = 5.0; // what your board runs on: 5.0 or 3.3
const int STEPS = 1023;  // the highest value of analogRead(): 4095 on an ESP32

MovingLevel<20> lastMinute(1); // 20 slots of 3 seconds
LevelLight light(65, 75);      // yellow from 65 dB(A), red from 75 dB(A)

float readLevel() {
  return analogRead(SENSOR) * VOLTS / STEPS * 50;
}

void setup() {
  Serial.begin(9600);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
}

void loop() {
  lastMinute.add(readLevel(), 0.125); // 8 times a second
  LevelLight::Color color = light.update(lastMinute.level());

  digitalWrite(GREEN_LED, color == LevelLight::Green);
  digitalWrite(YELLOW_LED, color == LevelLight::Yellow);
  digitalWrite(RED_LED, color == LevelLight::Red);

  Serial.println(lastMinute.level(), 1);
  delay(125);
}
