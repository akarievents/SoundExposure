/*
  SoundExposure: averages sound levels the right way and keeps track of the noise dose.

  You bring the levels in dB(A), from any sensor. This library doesn't read a microphone.

  Copyright (c) 2026 Akari Events, Berlin. MIT License.
*/
#ifndef SOUND_EXPOSURE_H
#define SOUND_EXPOSURE_H

#include <math.h>
#include <stdint.h>

/** The energy of a level, relative to 0 dB. 3 dB more is twice the energy, 10 dB more is ten times. */
float soundEnergy(float level);

/** And back: the level of an energy. 0 if there is none. */
float soundLevel(float energy);

/**
  A sum that stays exact while thousands of small numbers are added.
  A plain float would lose them after some hours (Kahan summation).
*/
class ExactSum {
  public:
    void add(float number);
    void reset();
    float value() const { return sum; }

  private:
    float sum = 0;
    float lost = 0;
};

/** The equivalent level (Leq): the steady level that has the same energy as everything you've added. */
class LevelAverage {
  public:
    /** level in dB, seconds: how long it lasted. */
    void add(float level, float seconds = 1);

    /** The equivalent level in dB. 0 if nothing has been added yet. */
    float level() const;

    /** The highest single level in dB. */
    float highest() const { return top; }

    float minutes() const { return time.value() / 60; }
    void reset();

  private:
    ExactSum energy;
    ExactSum time;
    float top = 0;
};

/**
  The equivalent level of the last minutes, for limits like "99 dB(A) over 30 minutes".
  SLOTS: into how many parts the time is split. More follow more closely and take 4 bytes each.
*/
template <uint8_t SLOTS = 30>
class MovingLevel {
  public:
    explicit MovingLevel(float minutes) : slotLength(minutes * 60 / SLOTS) {}

    /** level in dB, seconds: how long it lasted. */
    void add(float level, float seconds = 1) {
      if (isnan(level)) {
        return;
      }
      const float energy = soundEnergy(level);
      if (seconds > slotLength * (SLOTS + 1)) { // everything before is forgotten anyway
        seconds = slotLength * (SLOTS + 1);
      }
      while (seconds > 0) {
        const float room = slotLength - filled;
        const float part = seconds < room ? seconds : room;
        current.add(energy * part);
        filled += part;
        seconds -= part;
        if (filled >= slotLength * 0.99999f) {
          slots[next] = current.value() / filled;
          next = (next + 1) % SLOTS;
          if (used < SLOTS) {
            used++;
          }
          current.reset();
          filled = 0;
        }
      }
    }

    /** The equivalent level in dB, over the last minutes or since the start if that's shorter. 0 if nothing has been added yet. */
    float level() const {
      float energy = current.value();
      float time = filled;
      for (uint8_t i = 0; i < used; i++) {
        // the oldest slot leaves bit by bit, while the current one fills up
        const float length = (used == SLOTS && i == next) ? slotLength - filled : slotLength;
        energy += slots[i] * length;
        time += length;
      }
      return time > 0 ? soundLevel(energy / time) : 0;
    }

    /** Has it been running for the whole time? Before that, level() covers less. */
    bool complete() const { return used == SLOTS; }

    void reset() {
      current.reset();
      filled = 0;
      next = used = 0;
    }

  private:
    const float slotLength; // seconds
    float slots[SLOTS] = {}; // energy, the slots are used in turn
    ExactSum current;
    float filled = 0;
    uint8_t next = 0;
    uint8_t used = 0;
};

/**
  How much sound is allowed: at this level, the dose is used up after so many hours.
  Every `halving` dB more halve the time. Anything below `threshold` doesn't count.
*/
struct DoseRule {
  float level;     // dB(A)
  float hours;
  float halving;   // dB
  float threshold; // dB(A)
};

namespace SoundRules {
  /** European Union, Directive 2003/10/EC: at 85 dB(A) over 8 hours, ear protection is compulsory at work. */
  constexpr DoseRule EU_WORK = {85, 8, 3, 0};
  /** The same directive: from 80 dB(A) over 8 hours, employers have to provide ear protection. */
  constexpr DoseRule EU_WORK_LOWER = {80, 8, 3, 0};
  /** United States, NIOSH: the recommended limit at work. */
  constexpr DoseRule NIOSH = {85, 8, 3, 80};
  /** United States, OSHA: the legal limit at work (29 CFR 1910.95). Time halves every 5 dB only. */
  constexpr DoseRule OSHA = {90, 8, 5, 90};
  /** WHO and ITU (H.870) for listening to music: 40 hours a week at 80 dB(A). Reset it once a week. */
  constexpr DoseRule WHO_WEEK = {80, 40, 3, 0};
  /** The same for children: 40 hours a week at 75 dB(A). */
  constexpr DoseRule WHO_WEEK_CHILDREN = {75, 40, 3, 0};
}

/** The noise dose: how much of the allowed sound is used up. */
class SoundDose {
  public:
    explicit SoundDose(const DoseRule &rule = SoundRules::EU_WORK) : rule(rule) {}

    /** level in dB(A), seconds: how long it lasted. */
    void add(float level, float seconds = 1);

    /** 100 is the limit. It can be more. */
    float percent() const { return dose.value(); }

    /** How long you may stay at this level, from the start of the day. INFINITY if it doesn't count. */
    float minutesAllowed(float level) const;

    /** How long you may stay at this level from now on. 0 if the dose is used up. */
    float minutesLeft(float level) const;

    /** Goes on with a dose you've saved, for example in the EEPROM. Without a number it starts from zero. */
    void reset(float percent = 0);

  private:
    const DoseRule rule;
    ExactSum dose;
};

/**
  A traffic light that doesn't flicker: it turns up at once, and down again only
  when the level has dropped clearly below the limit.
*/
class LevelLight {
  public:
    enum Color : uint8_t { Green, Yellow, Red };

    /** yellow, red: from which level on, in dB(A). calm: how many dB below it the light turns down again. */
    LevelLight(float yellow, float red, float calm = 2) : yellow(yellow), red(red), calm(calm) {}

    Color update(float level);
    Color color() const { return now; }

  private:
    const float yellow;
    const float red;
    const float calm;
    Color now = Green;
};

#endif
