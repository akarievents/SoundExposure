/*
  How much of the day's noise dose is used up, and how long may I stay?

  Runs without a sensor: it plays through a working day in a few seconds.
  Open the serial monitor at 9600 baud.
*/
#include <SoundExposure.h>

struct Task {
  const char *name;
  float level; // dB(A) at your ear
  float minutes;
};

const Task day[] = {
  {"Office", 60, 180},
  {"Circular saw", 100, 5},
  {"Lunch in the canteen", 75, 45},
  {"Drilling", 95, 20},
  {"Clearing up", 80, 90}
};

SoundDose dose(SoundRules::EU_WORK); // also: NIOSH, OSHA, WHO_WEEK ...
LevelAverage average;

void setup() {
  Serial.begin(9600);
  while (!Serial) {} // boards with their own USB need a moment

  for (const Task &task : day) {
    dose.add(task.level, task.minutes * 60);
    average.add(task.level, task.minutes * 60);

    Serial.print(task.name);
    Serial.print(": ");
    Serial.print(task.level, 0);
    Serial.print(" dB(A) for ");
    Serial.print(task.minutes, 0);
    Serial.print(" min. Dose: ");
    Serial.print(dose.percent(), 0);
    Serial.print(" %, left at 95 dB(A): ");
    Serial.print(dose.minutesLeft(95), 0);
    Serial.println(" min");
  }

  Serial.print("Average of the day: ");
  Serial.print(average.level(), 1);
  Serial.println(" dB(A)");
}

void loop() {}
