// Plays the life of a machine to the part that decides. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>

#include "../firmware/machine_health/machine_watch.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static uint32_t now = 4294000000u;  // the clock goes through zero on the way
static machine::Limits l;
static machine::Watch* w;
static void looks(int count, float mms, float g, bool clipped = false) {
  for (int i = 0; i < count; i++) {
    now += 300000;
    w->vibration(mms, g, clipped, now, l);
  }
}
static void learn(machine::Watch& watch, float mms, float g) {
  w = &watch;
  w->follow(true);
  looks(machine::LEARN_LOOKS, mms, g);
  w->follow(false);
}

int main() {
  l = {0.5f, 0, 1.6f, 3, 750};
  machine::Watch a;
  w = &a;
  CHECK(a.follow(true) && !a.follow(true));
  // It learns only while the machine runs
  looks(100, 0.05f, 0.005f);
  CHECK(a.learning() && a.memory.progress.count == 0 && !a.running() && !a.everRan());
  looks(47, 2, 0.2f);
  CHECK(a.learning() && a.running() && !a.alarm());
  CHECK(a.ranMinutes() == 230);
  now += 300000;
  CHECK(a.vibration(2.4f, 0.22f, false, now, l) && !a.learning() && a.memory.known);
  CHECK(!a.follow(false));
  CHECK(a.limitMms(l) > 3.1f && a.limitMms(l) < 3.3f);
  // Normal: no alarm for a week
  looks(2000, 2.3f, 0.21f);
  CHECK(!a.alarm());
  // One knock, and two in a row, are not enough. Three are
  looks(1, 9, 1);
  looks(1, 2, 0.2f);
  looks(2, 9, 1);
  CHECK(!a.alarm());
  looks(1, 9, 1);
  CHECK(a.alarm());
  // Stopping the machine does not end the warning
  looks(500, 0.02f, 0.004f);
  CHECK(a.alarm() && !a.running());
  // Just under the limit is not good enough, normal is
  looks(10, 3.1f, 0.2f);
  CHECK(a.alarm());
  looks(3, 2, 0.2f);
  CHECK(!a.alarm());
  // A wearing bearing: the speed hardly changes, the high frequencies do
  looks(3, 2.1f, 0.5f);
  CHECK(a.alarm());
  // Learning again, after a repair, clears it. It is not compared with the old normal meanwhile
  CHECK(a.follow(true) && !a.alarm());
  looks(20, 1, 0.5f);
  CHECK(!a.alarm() && a.learning());
  // Learning called off: the old normal is still there
  CHECK(a.follow(false));
  looks(3, 2.1f, 0.5f);
  CHECK(a.alarm());

  // Hours are counted over many starts
  looks(1, 0, 0);
  CHECK(!a.running());
  const uint32_t before = a.ranMinutes();
  looks(3, 0, 0);
  CHECK(a.ranMinutes() == before);
  looks(4, 2, 0.2f);
  CHECK(a.ranMinutes() == 15);

  // Running for a hundred days without a stop
  looks(100 * 288, 2, 0.2f);
  CHECK(a.ranMinutes() == 15 + 100 * 1440);

  // A very smooth machine does not warn for nothing
  machine::Watch b;
  learn(b, 0.6f, 0.01f);
  looks(20, 1.05f, 0.05f);
  CHECK(!b.alarm());
  looks(3, 1.2f, 0.05f);
  CHECK(b.alarm());
  // One with a varying load: its highest counts
  machine::Watch c;
  w = &c;
  c.follow(true);
  for (int i = 0; i < 24; i++) { looks(1, 1, 0.1f); looks(1, 5, 0.5f); }
  CHECK(!c.learning());
  looks(10, 6, 0.6f);
  CHECK(!c.alarm());

  // The fixed limit works without any learning, and too hard to measure is too much
  machine::Watch d;
  w = &d;
  looks(10, 50, 5);
  CHECK(!d.alarm());
  l.highMms = 7;
  looks(3, 7.5f, 0.1f);
  CHECK(d.alarm());
  looks(3, 5, 0.1f);
  CHECK(!d.alarm());
  l.highMms = 0;
  looks(3, 5, 0.1f, true);
  CHECK(d.alarm());

  // Heat: twice above, and it ends five degrees below
  machine::Watch e;
  e.heat(760, l);
  CHECK(!e.alarm());
  e.heat(740, l);
  e.heat(760, l);
  CHECK(!e.alarm());
  e.heat(770, l);
  CHECK(e.alarm() && e.hot());
  e.heat(720, l);
  e.heat(720, l);
  CHECK(e.alarm());
  e.heat(690, l);
  e.heat(690, l);
  CHECK(!e.alarm());

  // Damage in the flash is found
  machine::Memory m = a.memory;
  m.check = m.sum();
  m.normal.sumMms += 1;
  CHECK(m.check != m.sum());

  std::printf(failures ? "%d checks failed\n" : "Decisions: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
