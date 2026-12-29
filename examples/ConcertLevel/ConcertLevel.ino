/*
  Keeps an eye on the level at the mixing desk.

  Many countries limit the average over some time, not the loudest moment.
  In Germany it's 99 dB(A) over 30 minutes (DIN 15905-5). The World Health
  Organization recommends 100 dB(A) over 15 minutes.
  The LED turns on as soon as the average comes within 1 dB of the limit.

  You need a sound level sensor that gives you dB(A), see readLevel(), and an
  LED on pin 13, where an Uno already has one.

  This is a help for the person at the desk. If the law asks you to measure,
  you need a calibrated meter.
*/
#include <SoundExposure.h>

const int SENSOR = A0;
const int LED = 13;
const float VOLTS = 5.0; // what your board runs on: 5.0 or 3.3
const int STEPS = 1023;  // the highest value of analogRead(): 4095 on an ESP32
const float LIMIT = 99;  // dB(A)

MovingLevel<30> lastHalfHour(30); // 30 slots of one minute
LevelAverage thisSecond;

float readLevel() { // for analog sensors with 50 dB per volt
  return analogRead(SENSOR) * VOLTS / STEPS * 50;
}

void setup() {
  Serial.begin(9600);
  pinMode(LED, OUTPUT);
}

void loop() {
  // eight readings make one second
  thisSecond.reset();
  for (int i = 0; i < 8; i++) {
    thisSecond.add(readLevel(), 0.125);
    delay(125);
  }
  lastHalfHour.add(thisSecond.level(), 1);

  digitalWrite(LED, lastHalfHour.level() > LIMIT - 1);
  Serial.print("Now ");
  Serial.print(thisSecond.level(), 1);
  Serial.print(" dB(A), last 30 minutes ");
  Serial.print(lastHalfHour.level(), 1);
  Serial.println(lastHalfHour.complete() ? " dB(A)" : " dB(A) so far");
}
