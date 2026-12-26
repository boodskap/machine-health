// Stands in for the shared sensor_node.h: settings, files, a battery, and no radio.
#pragma once
#include <map>
#include <string>
#include <vector>

#include "Arduino.h"
#include "SPI.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

constexpr uint8_t PIN_LORA_CS = D4;
struct Settings { sensorlink::Items<sensorlink::kMaxSettings> product; };
extern Settings settings;
extern bool describeNext, reportSoon;
extern int settingsSaved, filesWritten;
extern std::map<std::string, std::vector<uint8_t>> fakeFiles;
inline bool saveSettings(const Settings&) { settingsSaved++; return true; }
inline bool readFile(const char* name, void* data, size_t size) {
  if (!fakeFiles.count(name) || fakeFiles[name].size() != size) return false;
  memcpy(data, fakeFiles[name].data(), size);
  return true;
}
inline bool writeFile(const char* name, const void* data, size_t size) {
  filesWritten++;
  const uint8_t* d = static_cast<const uint8_t*>(data);
  fakeFiles[name] = std::vector<uint8_t>(d, d + size);
  return true;
}
extern uint16_t fakeBatteryMv;
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
inline int32_t setting(uint8_t code) { return settings.product.get(code, 0); }
inline void beginNode() {
  for (const sensorlink::Item& i : PRODUCT_SETTINGS) settings.product.add(i.code, i.value);
  prepareSensor();
}
inline void runNode() {}
