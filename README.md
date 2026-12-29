# SoundExposure

An Arduino library for sound levels. It averages them the right way and tells you how much of the day's noise dose is used up.

Decibels can't be averaged like temperatures. One minute at 90 dB and one minute at 80 dB make 87.4 dB, not 85, because 90 dB carry ten times the energy. That's why a noise monitor that takes the plain mean reads too low, and why limits are given as an equivalent level (Leq or LAeq).

```cpp
#include <SoundExposure.h>

LevelAverage average;    // since the start
MovingLevel<> last(15);  // the last 15 minutes
SoundDose dose;          // EU rule: 85 dB(A) for 8 hours is 100 %

void loop() {
  float level = readLevel();   // dB(A), from your sensor
  average.add(level, 0.125);   // it stands for 0.125 seconds
  last.add(level, 0.125);
  dose.add(level, 0.125);

  average.level();             // equivalent level in dB(A)
  last.level();
  dose.percent();              // 100 is the limit
  dose.minutesLeft(level);     // how long you may stay at this level
  delay(125);
}
```

It needs no other library. An Uno takes about half a millisecond per reading, and a moving average takes 138 bytes of memory.

## What you need

A sensor that gives you **dB(A)**. This library does the maths after that. It doesn't read a microphone, and a cheap microphone module without calibration doesn't measure decibels.

The examples fit analog sensors with 50 dB per volt, such as the [Gravity sound level meter](https://wiki.dfrobot.com/sen0232/) (SEN0232). On an ESP32, change `STEPS` at the top. For any other sensor, change `readLevel()`.

## Examples

- **NoiseTrafficLight**: green, yellow or red for a classroom, an office or a bar. A dropped book doesn't turn it red.
- **ConcertLevel**: the average of the last 30 minutes at the mixing desk, with a warning before the limit.
- **DailyDose**: a working day in a few seconds. Runs without a sensor.

## The parts

| | |
|---|---|
| `LevelAverage` | Equivalent level since the start. `add(level, seconds)`, `level()`, `highest()`, `minutes()`, `reset()` |
| `MovingLevel<30>(minutes)` | Equivalent level of the last minutes, split into 30 slots. `add`, `level()`, `complete()`, `reset()` |
| `SoundDose(rule)` | `add`, `percent()`, `minutesAllowed(level)`, `minutesLeft(level)`, `reset(percent)` |
| `LevelLight(yellow, red, calm)` | A traffic light that doesn't flicker. `update(level)`, `color()` |
| `soundEnergy(level)`, `soundLevel(energy)` | For your own maths |

`add` skips readings that aren't a number, which is what some sensors give you when a reading fails.

## The rules

| | Level | For | Half the time every | Counts from |
|---|---|---|---|---|
| `SoundRules::EU_WORK` | 85 dB(A) | 8 hours | 3 dB | |
| `SoundRules::EU_WORK_LOWER` | 80 dB(A) | 8 hours | 3 dB | |
| `SoundRules::NIOSH` | 85 dB(A) | 8 hours | 3 dB | 80 dB(A) |
| `SoundRules::OSHA` | 90 dB(A) | 8 hours | 5 dB | 90 dB(A) |
| `SoundRules::WHO_WEEK` | 80 dB(A) | 40 hours a week | 3 dB | |
| `SoundRules::WHO_WEEK_CHILDREN` | 75 dB(A) | 40 hours a week | 3 dB | |

Yours is missing? Write it down: `DoseRule mine = {87, 8, 3, 0};`

Sources: [Directive 2003/10/EC](https://osha.europa.eu/en/legislation/directives/82), [NIOSH](https://www.cdc.gov/niosh/noise/prevent/understand.html), [OSHA 29 CFR 1910.95](https://www.osha.gov/laws-regs/regulations/standardnumber/1910/1910.95), [WHO and ITU, H.870](https://www.who.int/publications/i/item/9789241515276), [WHO for venues and events](https://www.who.int/publications/i/item/9789240043114): 100 dB(A) on average over 15 minutes.

## Good to know

- This is for learning, for warning lights and for a feeling of how loud a room is. If a law asks you to measure, you need a calibrated meter and somebody who knows how to use it.
- The dose is about your ears, so measure where they are.
- Peaks such as a hammer blow are too short for these averages. They have limits of their own, in dB(C).
- `level()` is 0 until you've added something.

## Tests

`extras/test` runs on a computer: averages, eight hours with 230,400 readings, the tables of NIOSH and OSHA, failed readings. The same tests pass on a simulated Uno. The examples compile for Uno, Nano Every, MKR WiFi 1010, Uno R4 WiFi, ESP32, ESP32-C3 and ESP32-S3. They haven't run on real hardware yet, so tell us how it goes.

## Who made this

[Akari Events](https://www.akari-events.de/en/), a rental company for event technology in Berlin. How loud 85 or 100 dB(A) are, you'll find in our [decibel chart](https://www.akari-events.de/en/decibel-chart/). The code was written with Claude, an AI by Anthropic, and tested as described above.

[MIT License](LICENSE)
