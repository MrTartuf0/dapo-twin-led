// Test of the Bluetooth update (firmware/DapoIMU/DapoOTA.cpp) on the computer.
// The flash is an array and this file is the "browser": it sends a fake firmware using the
// protocol in docs/data-protocol.md, dropping some packets on purpose, and checks that:
//   - the whole image reaches the staging area and the CRC32 matches
//   - "apply" copies the staging area over the app and fixes the bootloader settings
//   - images that are too big or have a wrong CRC are rejected
//
//   make            (or: make test_ota && ./test_ota)

#include "Arduino.h"
#include "ArduinoBLE.h"
#include "../../firmware/DapoIMU/DapoOTA.h"
#include <random>
#include <vector>

uint64_t g_simUs = 0;
MockSerial Serial;
MockBLE BLE;
uint8_t g_flash[0x100000];
bool g_swapCalled = false;

static const uint32_t APP = 0x27000, STAGING = 0x8A000, SETTINGS = 0xFF000;

// in DapoOTA.cpp the characteristics are static: the test build (DAPO_HOST_TEST) exposes them like this
namespace dapo_ota {
BLECharacteristic& test_ctrl();
BLECharacteristic& test_data();
void reset_for_test();
}
static BLECharacteristic& otaCtrl() { return dapo_ota::test_ctrl(); }
static BLECharacteristic& otaData() { return dapo_ota::test_data(); }

static uint32_t crc32(const uint8_t* p, size_t n) {
  uint32_t c = 0xFFFFFFFF;
  while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320 & -(c & 1)); }
  return ~c;
}

static int failures = 0;
static void check(bool ok, const char* what, double v) {
  printf("%s %-54s %10.0f\n", ok ? "OK  " : "FAIL", what, v);
  if (!ok) failures++;
}

static void ctrl(std::vector<uint8_t> b) { otaCtrl().centralWrite(b.data(), (int)b.size()); }
static void put32(std::vector<uint8_t>& b, uint32_t v) { for (int i = 0; i < 4; i++) b.push_back(v >> (8 * i)); }
static uint32_t get32(const std::vector<uint8_t>& b, int at) { return b[at] | b[at + 1] << 8 | b[at + 2] << 16 | (uint32_t)b[at + 3] << 24; }

// runs loop() until a new notification arrives (or it times out)
static std::vector<uint8_t> waitNote(size_t before, int maxPolls = 200000) {
  for (int i = 0; i < maxPolls; i++) {
    dapo_ota::poll(); g_simUs += 1000;
    if (otaCtrl().sent->size() > before) return (*otaCtrl().sent)[before];
  }
  return {};
}

// full transfer, the way the browser does it: windows of 32 packets, then 'Q'
static bool transfer(const std::vector<uint8_t>& img, double lossRate, int& windows) {
  std::mt19937 rng(7);
  std::uniform_real_distribution<double> u(0, 1);
  size_t pad = (img.size() + 15) & ~size_t(15);
  std::vector<uint8_t> padded(img); padded.resize(pad, 0xFF);

  size_t n0 = otaCtrl().sent->size();
  std::vector<uint8_t> b = {'B'}; put32(b, (uint32_t)img.size()); put32(b, crc32(img.data(), img.size()));
  ctrl(b);
  auto k = waitNote(n0);
  if (k.size() != 5 || k[0] != 'K' || get32(k, 1) != 0) return false;

  uint32_t next = 0; windows = 0;
  while (next < pad) {
    for (int i = 0; i < 32 && next + 16 * i < pad; i++) {
      uint32_t off = next + 16 * i;
      if (u(rng) < lossRate) continue;               // packet lost on the way
      uint8_t pkt[20] = {(uint8_t)off, (uint8_t)(off >> 8), (uint8_t)(off >> 16), (uint8_t)(off >> 24)};
      memcpy(pkt + 4, &padded[off], 16);
      otaData().centralWrite(pkt, 20);
    }
    size_t before = otaCtrl().sent->size();
    ctrl({'Q'});
    auto ack = waitNote(before);
    if (ack.size() != 5 || ack[0] != 'K') return false;
    next = get32(ack, 1);
    if (++windows > 100000) return false;
  }
  return true;
}

int main() {
  memset(g_flash, 0xFF, sizeof g_flash);
  dapo_ota::begin();

  // "old" firmware in the app and bootloader settings as after an upload from the Arduino IDE
  for (uint32_t i = 0; i < 300000; i++) g_flash[APP + i] = (uint8_t)(i * 7);
  g_flash[SETTINGS + 0] = 0x01; g_flash[SETTINGS + 1] = 0x00;     // bank_0 = BANK_VALID_APP
  g_flash[SETTINGS + 2] = 0x34; g_flash[SETTINGS + 3] = 0x12;     // bank_0_crc = 0x1234
  g_flash[SETTINGS + 8] = 0xE0; g_flash[SETTINGS + 9] = 0x93; g_flash[SETTINGS + 10] = 0x04;   // bank_0_size = 300000
  // some garbage in the staging area, to be erased
  for (int i = 0; i < 5000; i++) g_flash[STAGING + i * 13] = 0;

  // new firmware: 351 637 bytes (not a multiple of 16) with pseudo-random content
  std::mt19937 rng(42);
  std::vector<uint8_t> img(351637);
  for (auto& c : img) c = (uint8_t)rng();

  check(dapo_ota::maxImageSize() == 405504, "maximum size (bytes)", dapo_ota::maxImageSize());

  int windows = 0;
  bool ok = transfer(img, 0.03, windows);
  check(ok, "transfer with 3% packet loss (windows)", windows);
  check(memcmp(&g_flash[STAGING], img.data(), img.size()) == 0, "staging identical to the new firmware (bytes)", (double)img.size());

  size_t before = otaCtrl().sent->size();
  ctrl({'V'});
  auto v = waitNote(before);
  check(v.size() == 6 && v[0] == 'V' && v[1] == 1, "CRC32 verified on the board", v.size() == 6 ? get32(v, 2) : 0);
  check(!dapo_ota::busy(), "after verification the board is no longer busy", 0);

  before = otaCtrl().sent->size();
  ctrl({'A'});
  auto a = waitNote(before);
  check(a.size() == 1 && a[0] == 'A', "'A' acknowledged before the reboot", 0);
  for (int i = 0; i < 1000 && !g_swapCalled; i++) { dapo_ota::poll(); g_simUs += 1000; }
  check(g_swapCalled, "copy from staging to app done", 0);
  check(memcmp(&g_flash[APP], img.data(), img.size()) == 0, "app = new firmware (bytes)", (double)img.size());
  uint16_t crcAfter = g_flash[SETTINGS + 2] | g_flash[SETTINGS + 3] << 8;
  uint32_t sizeAfter = g_flash[SETTINGS + 8] | g_flash[SETTINGS + 9] << 8 | g_flash[SETTINGS + 10] << 16 | (uint32_t)g_flash[SETTINGS + 11] << 24;
  check(crcAfter == 0 && g_flash[SETTINGS] == 1, "bootloader: app valid, CRC16 disabled", crcAfter);
  check(sizeAfter == img.size(), "bootloader: app size updated", sizeAfter);

  // --- cases to reject (starting again as on a freshly rebooted board) ---
  dapo_ota::reset_for_test();
  before = otaCtrl().sent->size();
  { std::vector<uint8_t> b = {'B'}; put32(b, 500000); put32(b, 0); ctrl(b); }
  auto e = waitNote(before, 10);
  check(e.size() == 2 && e[0] == 'E' && e[1] == 1, "image too big rejected (code)", e.size() == 2 ? e[1] : -1);

  std::vector<uint8_t> img2(20000, 0x5A);
  std::vector<uint8_t> bad = img2;                   // declared CRC of a different image
  bad[100] ^= 1;
  {
    size_t n0 = otaCtrl().sent->size();
    std::vector<uint8_t> b = {'B'}; put32(b, (uint32_t)img2.size()); put32(b, crc32(bad.data(), bad.size())); ctrl(b);
    waitNote(n0);
    for (uint32_t off = 0; off < img2.size(); off += 16) {
      uint8_t pkt[20] = {(uint8_t)off, (uint8_t)(off >> 8), (uint8_t)(off >> 16), (uint8_t)(off >> 24)};
      memcpy(pkt + 4, &img2[off], 16);
      otaData().centralWrite(pkt, 20);
    }
    before = otaCtrl().sent->size();
    ctrl({'V'});
    auto v2 = waitNote(before);
    check(v2.size() == 6 && v2[1] == 0, "wrong CRC rejected", v2.size() == 6 ? v2[1] : -1);
    before = otaCtrl().sent->size();
    ctrl({'A'});
    auto e2 = waitNote(before, 10);
    check(e2.size() == 2 && e2[0] == 'E' && e2[1] == 2, "'apply' without verification rejected (code)", e2.size() == 2 ? e2[1] : -1);
  }

  printf(failures ? "\n%d checks failed\n" : "\nAll good\n", failures);
  return failures ? 1 : 0;
}
