// Feeds made-up shaking of a known size through the filters. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <functional>

#include <initializer_list>
#include "../firmware/machine_health/vibration_math.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)
static const double PI2 = 6.283185307179586;
static const float STEP = 0.000488f;

// g is acceleration by time, on the first direction. Gravity is on the third.
static vibration::Result run(const std::function<double(double)>& g, double hz = 26667) {
  static vibration::Meter m;
  m = vibration::Meter();
  for (uint32_t i = 0; !m.done(); i++) {
    double v = std::round(g(i / hz) / STEP);
    if (v > 32767) v = 32767;
    if (v < -32768) v = -32768;
    const int16_t raw[3] = {static_cast<int16_t>(v), 0, 2049};
    m.add(raw, STEP);
  }
  return m.result();
}
// Acceleration in g of a shaking of `mms` RMS at f
static std::function<double(double)> shaking(double mms, double f) {
  const double peak = mms * std::sqrt(2.0) * PI2 * f / 9806.65;
  return [=](double t) { return peak * std::sin(PI2 * f * t + 0.7); };
}
static bool near(double a, double b, double share) { return std::fabs(a - b) <= share * b; }

int main() {
  // The speed is right all over the band, whatever the frequency
  for (double f : {16.0, 24.7, 49.5, 100.0, 300.0, 600.0}) {
    const vibration::Result r = run(shaking(4.5, f));
    if (!near(r.mms, 4.5, 0.05)) std::printf("%g Hz: %g mm/s\n", f, r.mms);
    CHECK(near(r.mms, 4.5, 0.05));
    CHECK(!r.clipped && !r.stuck);
  }
  // The edges of the band are about 3 dB down, and outside it is much less
  CHECK(near(run(shaking(4.5, 10)).mms, 4.5 * 0.707, 0.06));
  CHECK(near(run(shaking(4.5, 1000)).mms, 4.5 * 0.707, 0.06));
  CHECK(run(shaking(10, 3)).mms < 0.3);
  // A strong whine of a bearing at 3300 Hz must not be mistaken for slow shaking
  const auto whine = [](double t) { return 2 * std::sin(PI2 * 3300 * t); };
  CHECK(run(whine).mms < 0.05);
  CHECK(near(run(whine).bearingG, 2 / std::sqrt(2.0), 0.03));
  for (double f : {6600.0, 6650.0, 6700.0}) CHECK(run([=](double t) { return std::sin(PI2 * f * t); }).mms < 0.05);
  // Slow shaking does not show as bearing vibration
  CHECK(run(shaking(20, 50)).bearingG < 0.01);
  CHECK(run([](double t) { return std::sin(PI2 * 2000 * t); }).bearingG > 0.45);
  // Nothing but gravity
  const vibration::Result still = run([](double) { return 0.0; });
  CHECK(still.mms < 0.01 && still.bearingG < 0.001 && still.stuck);
  // The noise of the chip itself: about 75 millionths of a g per root hertz
  unsigned seed = 1;
  const auto noise = [&seed](double) {
    double s = 0;
    for (int i = 0; i < 12; i++) { seed = seed * 1103515245u + 12345u; s += (seed >> 16 & 0x7FFF) / 32768.0; }
    return (s - 6) * 75e-6 * std::sqrt(26667 / 2.0);
  };
  const vibration::Result quiet = run(noise);
  std::printf("Noise of the chip alone: %.3f mm/s, %.4f g\n", quiet.mms, quiet.bearingG);
  CHECK(quiet.mms < 0.08 && quiet.bearingG < 0.012 && !quiet.stuck);
  // The chip's clock may be 3 % off
  CHECK(near(run(shaking(4.5, 50), 26667 * 1.03).mms, 4.5, 0.06));
  // Harder than 16 g
  CHECK(run([](double t) { return 20 * std::sin(PI2 * 500 * t); }).clipped);
  // A first sample taken in the middle of a hard shake
  CHECK(near(run([](double t) { return 3 * std::cos(PI2 * 100 * t); }).mms, 3 / std::sqrt(2.0) * 9806.65 / (PI2 * 100), 0.05));

  std::printf(failures ? "%d checks failed\n" : "Vibration: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
