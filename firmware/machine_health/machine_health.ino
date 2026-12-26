// Machine health sensor: Seeed XIAO nRF52840 + Wio-SX1262, and a sensing head on the machine's
// bearing housing with an IIS3DWB vibration chip and a DS18B20 thermometer. Sleeping, radio, LoRaWAN
// and settings are in sensor_node.h, which every sensor product shares.
// It reports every few minutes at best. It must never be used to protect a machine or a person.
#include <OneWire.h>

#include "sensor_node.h"
#include "iis3dwb.h"
#include "machine_watch.h"
#include "vibration_math.h"

constexpr uint8_t PIN_HEAD_CS = D7;     // vibration chip. Its other wires are shared with the radio
constexpr uint8_t PIN_HEAD_HEAT = D6;   // thermometer, with 4.7 k to 3 V on the head's board
constexpr const char* LEARNED_FILE = "/learned";

struct State {
  bool alarm, running, fault, learning;
  bool operator!=(const State& o) const {
    return alarm != o.alarm || running != o.running || fault != o.fault || learning != o.learning;
  }
};

Iis3dwb chip(PIN_HEAD_CS);
OneWire heatBus(PIN_HEAD_HEAT);
machine::Watch watch;
bool memoryLoaded = false;
bool lookedOnce = false, vibrationGood = false, heatGood = false;
int vibrationMisses = 0, heatMisses = 0;
int16_t heatTenths = 0;
uint32_t lookedAt = 0;
State measured = {}, told = {};  // what the report on its way says, and the last one that arrived

// ---------- What it has learned, kept in flash ----------

void loadMemory() {
  if (memoryLoaded) return;
  memoryLoaded = true;
  machine::Memory saved;
  if (readFile(LEARNED_FILE, &saved, sizeof(saved)) && saved.version == watch.memory.version && saved.check == saved.sum()) watch.memory = saved;
}

void saveMemory() {
  watch.memory.check = watch.memory.sum();
  writeFile(LEARNED_FILE, &watch.memory, sizeof(watch.memory));
}

// ---------- Thermometer ----------

void startHeat() {
  // 11 bits: write the scratchpad (two spare bytes and the resolution), and then measure
  if (!heatBus.reset()) return;
  heatBus.skip();
  heatBus.write(0x4E);
  heatBus.write(0);
  heatBus.write(0);
  heatBus.write(0x5F);
  heatBus.reset();
  heatBus.skip();
  heatBus.write(0x44);  // takes 0.4 s
}

bool readHeat(int16_t& tenths) {
  uint8_t data[9];
  if (!heatBus.reset()) return false;
  heatBus.skip();
  heatBus.write(0xBE);
  for (uint8_t& b : data) b = heatBus.read();
  if (OneWire::crc8(data, 8) != data[8] || data[4] == 0) return false;
  const int16_t raw = static_cast<int16_t>(data[1] << 8 | data[0]);
  if (raw == 0x0550) return false;  // exactly 85 °C is what it says when it has not measured
  tenths = static_cast<int16_t>(lroundf(raw * 10 / 16.0f));
  return true;
}

// ---------- A look at the machine ----------

machine::Limits limits() {
  machine::Limits l;
  int s = setting(sensorlink::kSensitivity);
  if (s < 1) s = 1;
  if (s > 10) s = 10;
  l.runningMms = RUNNING_MMS[s - 1];
  l.highMms = setting(sensorlink::kHighVibration) / 100.0f;
  l.warnShare = setting(sensorlink::kWarnPercent) / 100.0f;
  const int looks = static_cast<int>((setting(sensorlink::kAlarmDelayMin) * 60000UL + LOOK_EVERY_MS - 1) / LOOK_EVERY_MS);
  l.looksToWarn = looks < 1 ? 1 : looks;
  l.highTenths = setting(sensorlink::kHighC) * 10;
  return l;
}

bool measureVibration(vibration::Result& result) {
  for (int attempt = 0; attempt < 2; attempt++) {
    vibration::Meter meter;
    if (!chip.measure(meter)) continue;
    result = meter.result();
    if (!result.stuck) return true;
  }
  return false;
}

// Takes about 1.5 s
void look() {
  loadMemory();
  const machine::Limits l = limits();
  bool save = watch.follow(setting(sensorlink::kLearn) != 0);

  startHeat();
  const uint32_t start = millis();
  vibration::Result shake;
  vibrationGood = measureVibration(shake);
  // A single miss is not yet a fault: a big motor that starts nearby can disturb the cable
  vibrationMisses = vibrationGood ? 0 : vibrationMisses + 1;
  if (vibrationGood) save |= watch.vibration(shake.mms, shake.bearingG, shake.clipped, millis(), l);

  const uint32_t passed = millis() - start;
  if (passed < 400) delay(400 - passed);
  heatGood = readHeat(heatTenths);
  heatMisses = heatGood ? 0 : heatMisses + 1;
  if (heatGood) watch.heat(heatTenths, l);

  if (save) saveMemory();
  if (setting(sensorlink::kLearn) != 0 && !watch.learning()) {
    // It knows enough: the setting goes back to 0, and the receiver is told
    settings.product.change(sensorlink::kLearn, 0);
    saveSettings(settings);
    describeNext = true;
  }
  lookedAt = millis();
  lookedOnce = true;
}

State stateNow() {
  return {watch.alarm(), watch.running(), vibrationMisses >= 2 || heatMisses >= 2, watch.learning()};
}

// ---------- What sensor_node.h asks for ----------

void prepareSensor() {
  // The vibration chip shares its wires with the radio, so it has to be quiet before the radio starts
  chip.release();
  digitalWrite(PIN_LORA_CS, HIGH);
  pinMode(PIN_LORA_CS, OUTPUT);
  digitalWrite(PIN_LORA_CS, HIGH);
  SPI.begin();
  delay(20);
  chip.begin();
}

// Asked every two seconds while the sensor sleeps.
bool reportNow() {
  if (!lookedOnce || millis() - lookedAt >= LOOK_EVERY_MS) {
    if (readBatteryMv() < BATTERY_STOP_MV) {
      lookedAt = millis();
      lookedOnce = true;
      return false;
    }
    look();
  }
  return stateNow() != told;
}

void measure(sensorlink::Report& report, float) {
  // reportNow() has a recent look. This is for the first round, and after new settings.
  if (!lookedOnce || reportSoon) look();
  measured = stateNow();
  report.values.add(sensorlink::kAlarm, measured.alarm);
  if (vibrationGood) {
    report.values.add(sensorlink::kRunning, measured.running);
    report.values.add(sensorlink::kVibration, lroundf(watch.mms() * 100));
    report.values.add(sensorlink::kBearingVibration, lroundf(watch.bearingG() * 1000));
  }
  if (heatGood) report.values.add(sensorlink::kTemperature, heatTenths);
  if (watch.everRan()) report.values.add(sensorlink::kRunTime, watch.ranMinutes());
  report.values.add(sensorlink::kLearning, measured.learning);
  report.values.add(sensorlink::kSensorFault, measured.fault);
}

void reported(bool delivered) {
  if (delivered) told = measured;
}

void setup() { beginNode(); }
void loop() { runNode(); }
