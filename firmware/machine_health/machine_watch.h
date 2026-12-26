// Decides whether the machine runs, learns what is normal for it, and warns when that changes.
// Plain C++, tested on a computer (tests/).
#pragma once
#include <math.h>
#include <stdint.h>

namespace machine {

struct Limits {
  float runningMms;        // it runs when it shakes more than this
  float highMms;           // too much for any machine of this kind, 0 = not used
  float warnShare;         // 1.5 = warn above 150 % of normal
  int looksToWarn;         // so many measurements in a row
  int highTenths;          // too warm, in tenths of a degree
};

// What is kept in flash
struct Normal {
  uint16_t count = 0;      // measurements it was learned from
  float sumMms = 0, sumG = 0, mostMms = 0, mostG = 0;

  void add(float mms, float g) {
    count++;
    sumMms += mms;
    sumG += g;
    mostMms = fmaxf(mostMms, mms);
    mostG = fmaxf(mostG, g);
  }
};
struct Memory {
  uint16_t version = 1;
  uint8_t learning = 0, known = 0;
  Normal normal;      // in use, if known
  Normal progress;    // being learned
  uint32_t check = 0;

  uint32_t sum() const {
    const float f[] = {normal.sumMms, normal.sumG, normal.mostMms, normal.mostG,
                       progress.sumMms, progress.sumG, progress.mostMms, progress.mostG};
    uint32_t s = 2166136261u;
    const auto mix = [&s](uint32_t v) { s = (s ^ v) * 16777619u; };
    mix(version);
    mix(learning | known << 8);
    mix(normal.count | static_cast<uint32_t>(progress.count) << 16);
    for (const float x : f) mix(static_cast<uint32_t>(x * 10000));
    return s;
  }
};

constexpr int LEARN_LOOKS = 48;      // four hours of running at one look every five minutes
constexpr float LEAST_MMS = 0.5f;    // smaller rises than these are never worth a warning
constexpr float LEAST_G = 0.05f;
constexpr float CLEAR_AT = 0.9f;     // a warning ends below this share of the limit
constexpr int COOLER_TENTHS = 50;    // and 5 degrees below the heat limit

class Watch {
 public:
  Memory memory;

  // Follows the "learn" setting. True when the flash has to be written.
  bool follow(bool wantLearning) {
    if (wantLearning == static_cast<bool>(memory.learning)) return false;
    memory.learning = wantLearning;
    memory.progress = Normal();
    over_ = under_ = 0;
    if (wantLearning) shaking_ = false;
    return true;
  }

  // One measurement of the vibration. True when the flash has to be written.
  bool vibration(float mms, float g, bool clipped, uint32_t now, const Limits& l) {
    mms_ = mms;
    g_ = g;
    const bool runs = mms > (running_ ? 0.7f * l.runningMms : l.runningMms);
    if (runs && !running_) {
      ranMinutes_ = 0;
      since_ = now;
    }
    // Counted up in minutes, because the clock in milliseconds starts again after seven weeks
    while (runs && now - since_ >= 60000) {
      since_ += 60000;
      ranMinutes_++;
    }
    everRan_ |= runs;
    running_ = runs;
    if (!runs) return false;  // what it said while it ran still holds

    const float limitMms = memory.known ? limit(memory.normal, &Normal::sumMms, &Normal::mostMms, LEAST_MMS, l) : 0;
    const float limitG = memory.known ? limit(memory.normal, &Normal::sumG, &Normal::mostG, LEAST_G, l) : 0;
    // While it learns again, only the fixed limit counts
    const bool compare = memory.known && !memory.learning;
    const float mostShare = fmaxf(l.highMms > 0 ? mms / l.highMms : 0, compare ? fmaxf(mms / limitMms, g / limitG) : 0);
    if (clipped || mostShare > 1) {
      under_ = 0;
      if (++over_ >= l.looksToWarn) shaking_ = true;
    } else {
      over_ = 0;
      if (mostShare < CLEAR_AT) {
        if (++under_ >= l.looksToWarn) shaking_ = false;
      } else {
        under_ = 0;
      }
    }

    if (!memory.learning || clipped) return false;
    memory.progress.add(mms, g);
    if (memory.progress.count >= LEARN_LOOKS) {
      memory.normal = memory.progress;
      memory.progress = Normal();
      memory.known = 1;
      memory.learning = 0;
      over_ = under_ = 0;
      return true;
    }
    return memory.progress.count % 8 == 0;
  }

  void heat(int tenths, const Limits& l) {
    const bool counts = hot_ ? tenths < l.highTenths - COOLER_TENTHS : tenths > l.highTenths;
    if (!counts) {
      heatLooks_ = 0;
    } else if (++heatLooks_ >= 2) {
      hot_ = !hot_;
      heatLooks_ = 0;
    }
  }

  bool running() const { return running_; }
  bool alarm() const { return shaking_ || hot_; }
  bool shaking() const { return shaking_; }
  bool hot() const { return hot_; }
  bool learning() const { return memory.learning; }
  bool everRan() const { return everRan_; }
  uint32_t ranMinutes() const { return ranMinutes_; }
  float mms() const { return mms_; }
  float bearingG() const { return g_; }

  float limitMms(const Limits& l) const { return limit(memory.normal, &Normal::sumMms, &Normal::mostMms, LEAST_MMS, l); }
  float limitG(const Limits& l) const { return limit(memory.normal, &Normal::sumG, &Normal::mostG, LEAST_G, l); }

 private:
  static float limit(const Normal& n, float Normal::*sum, float Normal::*most, float least, const Limits& l) {
    const float mean = n.count ? n.*sum / n.count : 0;
    return fmaxf(fmaxf(mean * l.warnShare, n.*most * 1.25f), mean + least);
  }

  bool running_ = false, everRan_ = false, shaking_ = false, hot_ = false;
  int over_ = 0, under_ = 0, heatLooks_ = 0;
  uint32_t since_ = 0, ranMinutes_ = 0;
  float mms_ = 0, g_ = 0;
};

}  // namespace machine
