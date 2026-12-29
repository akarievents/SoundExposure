/*
  SoundExposure: averages sound levels the right way and keeps track of the noise dose.
  Copyright (c) 2026 Akari Events, Berlin. MIT License.
*/
#include "SoundExposure.h"

float soundEnergy(float level) {
  return pow(10.0f, level / 10);
}

float soundLevel(float energy) {
  return energy > 0 ? 10 * log10(energy) : 0;
}

void ExactSum::add(float number) {
  const float missing = number - lost;
  const float next = sum + missing;
  lost = (next - sum) - missing; // what didn't fit into the sum this time
  sum = next;
}

void ExactSum::reset() {
  sum = lost = 0;
}

void LevelAverage::add(float level, float seconds) {
  if (!(seconds > 0) || isnan(level)) { // some sensors say "not a number" when a reading fails
    return;
  }
  energy.add(soundEnergy(level) * seconds);
  time.add(seconds);
  if (level > top) {
    top = level;
  }
}

float LevelAverage::level() const {
  return time.value() > 0 ? soundLevel(energy.value() / time.value()) : 0;
}

void LevelAverage::reset() {
  energy.reset();
  time.reset();
  top = 0;
}

float SoundDose::minutesAllowed(float level) const {
  return level < rule.threshold ? INFINITY : rule.hours * 60 * pow(2.0f, (rule.level - level) / rule.halving);
}

void SoundDose::add(float level, float seconds) {
  if (seconds > 0 && level >= rule.threshold) {
    dose.add(100 * seconds / 60 / minutesAllowed(level));
  }
}

float SoundDose::minutesLeft(float level) const {
  const float left = 1 - dose.value() / 100;
  return left > 0 ? left * minutesAllowed(level) : 0;
}

void SoundDose::reset(float percent) {
  dose.reset();
  dose.add(percent);
}

LevelLight::Color LevelLight::update(float level) {
  if (level >= red || (now == Red && level > red - calm)) {
    now = Red;
  } else if (level >= yellow || (now != Green && level > yellow - calm)) {
    now = Yellow;
  } else {
    now = Green;
  }
  return now;
}
