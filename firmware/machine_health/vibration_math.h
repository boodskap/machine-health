// Turns raw acceleration into the two numbers that say how a machine is doing:
//  - vibration: speed of the shaking, mm/s RMS, about 10 to 1000 Hz. Rises with imbalance, a bent
//    shaft, bad alignment and loose feet.
//  - bearing vibration: acceleration, g RMS, above 2 kHz up to what the chip can follow (about
//    6 kHz). Rises early when a rolling bearing wears or runs dry.
// Plain C++, tested on a computer (tests/).
#pragma once
#include <math.h>
#include <stdint.h>

namespace vibration {

constexpr float SAMPLE_HZ = 26667.0f;  // of the IIS3DWB, a few percent more or less
constexpr int SLOWER = 2;              // the mm/s part works with every second sample, after a filter
constexpr uint32_t SETTLE_SAMPLES = 10667;    // 0.4 s until the filters have forgotten the start
constexpr uint32_t MEASURE_SAMPLES = 26667;   // then 1 s that counts
constexpr int16_t FULL = 32700;               // the chip's range is used up: it shook harder than 16 g

// Two poles and two zeros. The formulas are from Robert Bristow-Johnson's Audio EQ Cookbook.
struct Filter {
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

  enum Kind { kLowPass, kHighPass, kBandPass };
  void design(Kind kind, float hz, float q, float sampleHz) {
    const double w = 2 * 3.14159265358979 * hz / sampleHz, c = cos(w), alpha = sin(w) / (2 * q), a0 = 1 + alpha;
    if (kind == kBandPass) {
      b0 = alpha / a0;
      b1 = 0;
      b2 = -b0;
    } else {
      const double k = kind == kLowPass ? 1 - c : 1 + c;
      b0 = b2 = k / 2 / a0;
      b1 = (kind == kLowPass ? k : -k) / a0;
    }
    a1 = -2 * c / a0;
    a2 = (1 - alpha) / a0;
  }
  float run(float x) {
    const float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};

// A pair of filters with these two makes a fourth-order Butterworth filter
constexpr float Q1 = 0.5412f, Q2 = 1.3066f;

struct Result {
  float mms = 0;         // vibration, of the direction that shakes most
  float bearingG = 0;    // bearing vibration, of the direction that shakes most
  bool clipped = false;  // harder than the chip can measure: both numbers are too low
  bool stuck = false;    // the chip answers, but always the same: broken
};

class Meter {
 public:
  Meter() {
    // Acceleration in g to speed in mm/s. The last filter also integrates: a band-pass is a high-pass
    // followed by an integrator, times this factor. So no slow drift can build up.
    constexpr float LOW_HZ = 10;
    toMms_ = 9806.65f / (2 * 3.14159265f * LOW_HZ / Q1);
    for (Axis& a : axes_) {
      a.low[0].design(Filter::kLowPass, 1000, Q1, SAMPLE_HZ);
      a.low[1].design(Filter::kLowPass, 1000, Q2, SAMPLE_HZ);
      a.steady.design(Filter::kHighPass, LOW_HZ, Q2, SAMPLE_HZ / SLOWER);
      a.speed.design(Filter::kBandPass, LOW_HZ, Q1, SAMPLE_HZ / SLOWER);
      a.high[0].design(Filter::kHighPass, 2000, Q1, SAMPLE_HZ);
      a.high[1].design(Filter::kHighPass, 2000, Q2, SAMPLE_HZ);
    }
  }

  // One sample of the three directions, as the chip gives it
  void add(const int16_t raw[3], float gPerStep) {
    const bool counts = seen_ >= SETTLE_SAMPLES;
    const bool slow = seen_ % SLOWER == 0;
    for (int i = 0; i < 3; i++) {
      Axis& a = axes_[i];
      if (seen_ == 0) a.first = raw[i];  // mostly gravity: the filters settle sooner without it
      if (raw[i] != a.first) moved_ = true;
      if (raw[i] >= FULL || raw[i] <= -FULL) clipped_ = true;
      const float g = (static_cast<float>(raw[i]) - a.first) * gPerStep;
      const float high = a.high[1].run(a.high[0].run(g));
      const float low = a.low[1].run(a.low[0].run(g));
      if (counts) a.highSum += high * high;
      if (!slow) continue;
      const float speed = a.speed.run(a.steady.run(low)) * toMms_;
      if (counts) a.speedSum += speed * speed;
    }
    if (counts && slow) slowCounted_++;
    seen_++;
  }

  bool done() const { return seen_ >= SETTLE_SAMPLES + MEASURE_SAMPLES; }

  Result result() const {
    Result r;
    if (!done()) return r;
    for (const Axis& a : axes_) {
      r.mms = fmaxf(r.mms, sqrtf(a.speedSum / slowCounted_));
      r.bearingG = fmaxf(r.bearingG, sqrtf(a.highSum / (seen_ - SETTLE_SAMPLES)));
    }
    r.clipped = clipped_;
    r.stuck = !moved_;
    return r;
  }

 private:
  struct Axis {
    Filter low[2], steady, speed, high[2];
    float speedSum = 0, highSum = 0;
    int16_t first = 0;
  };
  Axis axes_[3];
  float toMms_ = 0;
  uint32_t seen_ = 0, slowCounted_ = 0;
  bool clipped_ = false, moved_ = false;
};

}  // namespace vibration
