// Tests on a computer. Run in this folder: g++ -std=c++11 -Wall -Wextra -I../../src test.cpp ../../src/SoundExposure.cpp -o test && ./test
#include <SoundExposure.h>
#include <stdio.h>

int failures = 0;

void near(const char *what, float is, float should, float off = 0.05) {
  if (!(fabs(is - should) <= off)) {
    printf("%s: %f instead of %f\n", what, is, should);
    failures++;
  }
}

int main() {
  // Averages: 90 and 80 dB for the same time make 87.4 dB, not 85
  LevelAverage average;
  near("empty", average.level(), 0);
  average.add(90, 60);
  average.add(80, 60);
  near("two levels", average.level(), 87.4);
  near("highest", average.highest(), 90);
  near("minutes", average.minutes(), 2);
  average.reset();
  near("after reset", average.level() + average.highest() + average.minutes(), 0);
  average.add(100, 1);
  average.add(0, 9);
  near("a tenth of the time is 10 dB less", average.level(), 90);

  average.add(NAN, 60);
  near("a failed reading doesn't count", average.level(), 90);

  // Eight hours, eight times a second: 230,400 numbers. A plain float would drift
  LevelAverage shift;
  SoundDose eightHours;
  for (long i = 0; i < 8L * 3600 * 8; i++) {
    shift.add(85, 0.125);
    eightHours.add(85, 0.125);
  }
  near("eight hours", shift.level(), 85, 0.001);
  near("eight hours in minutes", shift.minutes(), 480, 0.001);
  near("eight hours at 85 dB(A) are the whole dose", eightHours.percent(), 100, 0.01);

  // Moving average: forgets what is older
  MovingLevel<30> halfHour(30);
  near("empty window", halfHour.level(), 0);
  for (int i = 0; i < 1800; i++) {
    halfHour.add(100);
  }
  near("steady", halfHour.level(), 100);
  if (!halfHour.complete()) {
    printf("The window should be complete after 30 minutes\n");
    failures++;
  }
  for (int i = 0; i < 900; i++) {
    halfHour.add(0);
  }
  near("half of it silent", halfHour.level(), 97);
  for (int i = 0; i < 890; i++) {
    halfHour.add(0);
  }
  near("ten seconds left of 1800", halfHour.level(), 100 + 10 * log10(10.0 / 1800), 0.3);
  for (int i = 0; i < 30; i++) {
    halfHour.add(0);
  }
  near("all silent", halfHour.level(), 0, 0.1);
  halfHour.reset();
  halfHour.add(94, 5);
  near("since the start", halfHour.level(), 94);
  halfHour.add(80, 100000); // much longer than the window
  near("one long step", halfHour.level(), 80);
  halfHour.add(NAN, 5);
  near("a failed reading here", halfHour.level(), 80);
  MovingLevel<4> coarse(1);
  coarse.add(90, 7.5);
  coarse.add(90, 31.25);
  near("steps across slots", coarse.level(), 90);

  // Dose: 3 dB more halve the time
  SoundDose eu(SoundRules::EU_WORK);
  near("EU 85", eu.minutesAllowed(85), 480);
  near("EU 88", eu.minutesAllowed(88), 240);
  near("EU 100", eu.minutesAllowed(100), 15);
  eu.add(95, 24 * 60);
  near("24 minutes at 95 dB(A)", eu.percent(), 50.4, 0.1);
  near("left at 95", eu.minutesLeft(95), 23.6, 0.1);
  eu.add(NAN, 600);
  near("a failed reading in the dose", eu.percent(), 50.4, 0.1);
  eu.add(110, 600);
  near("used up", eu.minutesLeft(60), 0);
  eu.reset(40);
  near("goes on after a restart", eu.percent(), 40);

  // The table of OSHA, 29 CFR 1910.95, G-16. It's rounded to half hours
  SoundDose osha(SoundRules::OSHA);
  const float oshaTable[][2] = {{90, 8}, {92, 6}, {95, 4}, {97, 3}, {100, 2}, {102, 1.5}, {105, 1}, {110, 0.5}, {115, 0.25}};
  for (const auto &row : oshaTable) {
    near("OSHA", osha.minutesAllowed(row[0]) / 60, row[1], row[1] * 0.02);
  }
  osha.add(89, 100000);
  near("OSHA doesn't count less than 90", osha.percent(), 0);
  if (!isinf(osha.minutesLeft(80))) {
    printf("80 dB(A) should be without a limit for OSHA\n");
    failures++;
  }

  // The table of NIOSH, in minutes
  SoundDose niosh(SoundRules::NIOSH);
  const float nioshTable[][2] = {{85, 480}, {88, 240}, {91, 120}, {94, 60}, {97, 30}, {100, 15}};
  for (const auto &row : nioshTable) {
    near("NIOSH", niosh.minutesAllowed(row[0]), row[1]);
  }
  niosh.add(79, 100000);
  near("NIOSH doesn't count less than 80", niosh.percent(), 0);

  // WHO and ITU, for a week: 80 dB(A) 40 h, 89 dB(A) 5 h, 98 dB(A) 37.5 min
  SoundDose who(SoundRules::WHO_WEEK);
  near("WHO 80", who.minutesAllowed(80), 2400);
  near("WHO 89", who.minutesAllowed(89), 300);
  near("WHO 98", who.minutesAllowed(98), 37.5);

  // The light goes up at once and down only when it's clearly quieter
  LevelLight light(65, 75, 2);
  const float levels[] = {50, 65, 64, 63.5, 62.9, 74.9, 75, 74, 73.1, 72.9, 63.1, 63, 80, 60};
  const char expected[] = "GYYYGYRRRYYGRG";
  for (int i = 0; expected[i]; i++) {
    const char color = "GYR"[light.update(levels[i])];
    if (color != expected[i]) {
      printf("Light at step %d (%.1f dB): %c instead of %c\n", i, levels[i], color, expected[i]);
      failures++;
    }
  }

  printf(failures ? "%d tests failed\n" : "All good.\n", failures);
  return failures > 0;
}
