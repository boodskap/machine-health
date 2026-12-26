// Runs the sketch itself against a pretend sensing head on a pretend motor. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>

#include "OneWire.h"
#include "sensor_node.h"
uint32_t fakeMs = 0;
uint16_t fakeBatteryMv = 4000;
FakeProbe fakeProbes[8];
FakeSpi SPI;
Settings settings;
bool describeNext = false, reportSoon = false;
int settingsSaved = 0, filesWritten = 0;
std::map<std::string, std::vector<uint8_t>> fakeFiles;

// ---------- The pretend IIS3DWB ----------

struct FakeChip {
  uint8_t reg[128] = {};
  bool there = true, dead = false;     // dead: answers, but always the same
  bool selected = false;
  int slowBus = 0;                     // extra ms lost at each reading of the memory
  double mms = 0, whineG = 0;
  double samples = 0, taken = 0;
  long total = 0;                      // samples read
  int errors = 0;
  bool on() const { return reg[0x10] == 0xA4 && (reg[0x0A] & 7) == 6 && reg[0x09] == 0x0A; }
  void time(uint32_t ms) { if (on()) samples += ms * 26.667; }
  int waiting() const { const int n = static_cast<int>(samples - taken); return n > 512 ? 512 : n; }
  int16_t value(int axis, double n) const {
    if (dead) return 100;
    const double t = n / 26667.0, w = 6.283185307 * 49.3;
    double g = axis == 2 ? 1 : 0;
    if (axis == 0) g += mms * 1.41421356 * w / 9806.65 * sin(w * t) + whineG * 1.41421356 * sin(6.283185307 * 3120 * t);
    return static_cast<int16_t>(lround(g / 0.000488) + (static_cast<long>(n) * 7919 % 3) - 1);
  }
  void transfer(uint8_t* d, size_t size) {
    if (!there) { memset(d, 0xFF, size); return; }
    const uint8_t a = d[0] & 0x7F;
    if (!(d[0] & 0x80)) {
      for (size_t i = 1; i < size; i++) reg[a + i - 1] = d[i];
      if (a == 0x12 && (d[1] & 1)) { memset(reg, 0, sizeof(reg)); reg[0x12] = 0x04; }
      if (a == 0x0A && d[1] == 0) samples = taken = 0;
      return;
    }
    if (a == 0x78) {
      fakeMs += slowBus;
      time(slowBus);
      for (size_t i = 1; i + 6 < size; i += 7) {
        d[i] = 0x02 << 3 | 1;
        for (int axis = 0; axis < 3; axis++) {
          const int16_t v = value(axis, taken);
          d[i + 1 + axis * 2] = static_cast<uint8_t>(v & 0xFF);
          d[i + 2 + axis * 2] = static_cast<uint8_t>(static_cast<uint16_t>(v) >> 8);
        }
        taken++;
        total++;
      }
      return;
    }
    const int n = waiting();
    reg[0x0F] = 0x7B;
    reg[0x3A] = static_cast<uint8_t>(n & 0xFF);
    reg[0x3B] = static_cast<uint8_t>(n >> 8 | (samples - taken > 512 ? 0x48 : 0));
    for (size_t i = 1; i < size; i++) d[i] = reg[a + i - 1];
  }
} head;

void FakeSpi::transfer(const void* out, void* in, size_t size) {
  if (in != out) memmove(in, out, size);
  if (!head.selected) head.errors++;
  else head.transfer(static_cast<uint8_t*>(in), size);
}
void delay(uint32_t ms) { fakeMs += ms; head.time(ms); }

#include "machine_health.ino"

void digitalWrite(uint8_t pin, uint8_t level) { if (pin == PIN_HEAD_CS) head.selected = level == LOW; }

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static void heat(float c) { fakeProbes[PIN_HEAD_HEAT].raw = static_cast<int16_t>(c * 16); }
static int early = 0;
static bool receiverThere = true;
static sensorlink::Report round() {
  sensorlink::Report r;
  measure(r, 25);
  reported(receiverThere);
  return r;
}
static sensorlink::Report last;
static void sleepMinutes(uint32_t minutes) {
  const uint32_t start = millis();
  while (millis() - start < minutes * 60000) {
    if (reportNow()) {
      early++;
      last = round();
    }
    delay(2000);
  }
}
static int32_t val(uint8_t code) { return last.values.get(code, -1); }
using namespace sensorlink;

int main() {
  heat(31);
  setup();
  CHECK(head.reg[0x13] == 0x04 && !head.selected);  // deaf to the radio's traffic from the start
  last = round();
  CHECK(last.values.count == 7);
  CHECK(last.values.list[0].code == kAlarm && val(kAlarm) == 0 && val(kRunning) == 0);
  CHECK(val(kVibration) < 5 && val(kTemperature) == 310 && val(kLearning) == 1 && val(kSensorFault) == 0);
  CHECK(!last.values.find(kRunTime));
  CHECK(head.reg[0x10] == 0);  // it rests between two looks
  sleepMinutes(120);
  CHECK(early == 0);

  // The motor starts: told within five minutes. It learns for four hours, and sets "learn" back to 0
  head.mms = 2;
  head.whineG = 0.15;
  heat(48);
  sleepMinutes(6);
  CHECK(early == 1 && val(kRunning) == 1 && val(kVibration) >= 195 && val(kVibration) <= 205);
  CHECK(val(kBearingVibration) >= 145 && val(kBearingVibration) <= 155);
  CHECK(setting(kLearn) == 1);
  const int before = filesWritten;
  sleepMinutes(245);
  CHECK(early == 2 && val(kLearning) == 0 && val(kAlarm) == 0 && setting(kLearn) == 0 && describeNext && settingsSaved == 1);
  CHECK(filesWritten - before <= 7);
  last = round();
  CHECK(val(kRunTime) >= 235 && val(kRunTime) <= 260 && val(kTemperature) == 480);
  // A day of normal work
  early = 0;
  sleepMinutes(1440);
  CHECK(early == 0);

  // What it learned survives a restart
  watch = machine::Watch();
  memoryLoaded = false;
  sleepMinutes(6);
  CHECK(watch.memory.known && !watch.learning());
  early = 0;

  // A bearing wears: warned after three looks
  head.whineG = 0.6;
  sleepMinutes(9);
  CHECK(early == 0);
  sleepMinutes(8);
  CHECK(early == 1 && val(kAlarm) == 1 && val(kBearingVibration) > 550);
  head.mms = head.whineG = 0;  // stopped: the warning stays
  sleepMinutes(120);
  CHECK(early == 2 && val(kAlarm) == 1 && val(kRunning) == 0);
  // Repaired, and told to learn again
  settings.product.change(kLearn, 1);
  reportSoon = true;
  last = round();
  reportSoon = false;
  CHECK(val(kAlarm) == 0 && val(kLearning) == 1);
  head.mms = 1.5;
  head.whineG = 0.1;
  sleepMinutes(260);
  CHECK(val(kLearning) == 0 && val(kAlarm) == 0 && setting(kLearn) == 0);

  // Too warm
  early = 0;
  heat(82);
  sleepMinutes(11);
  CHECK(early == 1 && val(kAlarm) == 1 && val(kTemperature) == 820);
  heat(50);
  sleepMinutes(11);
  CHECK(early == 2 && val(kAlarm) == 0);

  // The cable comes off: a fault, and nothing is made up
  early = 0;
  head.there = false;
  fakeProbes[PIN_HEAD_HEAT].there = false;
  sleepMinutes(11);
  CHECK(early == 1 && val(kSensorFault) == 1 && !last.values.find(kVibration) && !last.values.find(kTemperature) && !last.values.find(kRunning));
  head.there = true;
  fakeProbes[PIN_HEAD_HEAT].there = true;
  sleepMinutes(6);
  CHECK(early == 2 && val(kSensorFault) == 0 && val(kVibration) > 140);
  // A chip that always says the same is broken too
  head.dead = true;
  sleepMinutes(11);
  CHECK(early == 3 && val(kSensorFault) == 1);
  head.dead = false;
  sleepMinutes(6);
  // Samples lost on a slow bus are noticed
  head.slowBus = 30;
  sleepMinutes(11);
  CHECK(val(kSensorFault) == 1);
  head.slowBus = 0;
  sleepMinutes(6);
  CHECK(val(kSensorFault) == 0);

  // The receiver is off when the machine stops: it keeps trying
  receiverThere = false;
  early = 0;
  head.mms = head.whineG = 0;
  sleepMinutes(7);
  CHECK(early > 1);
  receiverThere = true;
  sleepMinutes(1);
  early = 0;
  sleepMinutes(30);
  CHECK(early == 0);

  // An empty battery is left alone
  fakeBatteryMv = 3200;
  const long samples = head.total;
  head.mms = 5;
  sleepMinutes(200);
  CHECK(early == 0 && head.total == samples);
  CHECK(head.errors == 0);

  std::printf(failures ? "%d checks failed\n" : "Sketch: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
