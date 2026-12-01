#include "DapoOTA.h"
#include <string.h>

#ifndef DAPO_HOST_TEST
#include "nrf.h"
#else
// in the PC test the flash is an array (see tests/firmware-sim)
extern uint8_t g_flash[];
extern bool g_swapCalled;
#endif

namespace dapo_ota {

// ---------------- flash map ----------------
static const uint32_t APP_START     = 0x27000;
static const uint32_t STAGING_START = 0x8A000;
static const uint32_t STAGING_END   = 0xED000;
static const uint32_t PAGE          = 4096;
static const uint32_t SETTINGS_ADDR = 0xFF000;   // Adafruit bootloader settings (nRF52840)
static const uint32_t MAX_IMAGE     = STAGING_END - STAGING_START;   // 0x63000 = 405504 bytes
static_assert(STAGING_START - APP_START == MAX_IMAGE, "app and staging must be the same size");

// ---------------- Bluetooth ----------------
BLEService service("a7f3c110-5d2e-4f8b-9e61-3c0d7b2a9e10");
static BLECharacteristic ctrlChar("a7f3c111-5d2e-4f8b-9e61-3c0d7b2a9e10", BLEWrite | BLENotify, 20);
static BLECharacteristic dataChar("a7f3c112-5d2e-4f8b-9e61-3c0d7b2a9e10", BLEWriteWithoutResponse, 20);

// ---------------- state ----------------
enum State : uint8_t { IDLE, ERASING, RECEIVING, VERIFYING, VERIFIED, APPLYING };
static State state = IDLE;
static uint32_t imgSize = 0, padSize = 0, imgCrc = 0;
static uint32_t expected = 0;                 // next expected offset
static uint32_t erasePage = 0, eraseSlices = 0;
static uint32_t crcPos = 0, crcRun = 0;
static uint32_t applyAtMs = 0;
static volatile bool wantAck = false;
static uint8_t pendingErr = 0;
static bool pendingVerify = false, verifyOk = false, pendingApplyAck = false;

enum Err : uint8_t { E_TOO_BIG = 1, E_STATE = 2, E_CRC = 3, E_FLASH = 4 };

// ---------------- flash access ----------------
#ifdef DAPO_HOST_TEST
static const uint8_t* flashPtr(uint32_t a) { return &g_flash[a]; }
static bool flashEraseSlice(uint32_t a) { memset(&g_flash[a], 0xFF, PAGE); return true; }
static void flashWrite16(uint32_t a, const uint8_t* src) { for (int i = 0; i < 16; i++) g_flash[a + i] &= src[i]; }
static void swapAndReset(uint32_t size, const uint8_t* settings) {
  memcpy(&g_flash[APP_START], &g_flash[STAGING_START], (size + PAGE - 1) / PAGE * PAGE);
  if (settings) memcpy(&g_flash[SETTINGS_ADDR], settings, PAGE);
  g_swapCalled = true;
}
#else
static const uint8_t* flashPtr(uint32_t a) { return (const uint8_t*)a; }
static inline void nvmcWait() { while (NRF_NVMC->READY == NVMC_READY_READY_Busy) {} }

// erases a 10 ms "slice": with whole pages (85 ms) Bluetooth would miss events
static bool flashEraseSlice(uint32_t a) {
  NRF_NVMC->ERASEPAGEPARTIALCFG = 10;
  NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Een; nvmcWait();
  NRF_NVMC->ERASEPAGEPARTIAL = a; nvmcWait();
  NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren; nvmcWait();
  return true;
}
static void flashWrite16(uint32_t a, const uint8_t* src) {
  NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen; nvmcWait();
  for (int i = 0; i < 4; i++) {
    uint32_t w; memcpy(&w, src + 4 * i, 4);
    *(volatile uint32_t*)(a + 4 * i) = w;
    nvmcWait();
  }
  NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren; nvmcWait();
}

// Runs from RAM (.data section, copied at startup): overwrites the app with the staging area,
// updates the bootloader settings if needed and reboots. No calls to functions in flash
// in here: the app flash gets erased while this runs.
__attribute__((section(".data.dapo_ota_swap"), noinline, long_call, used))
static void swapAndReset(uint32_t size, const uint8_t* settings) {
  uint32_t pages = (size + PAGE - 1) / PAGE;
  for (uint32_t p = 0; p < pages; p++) {
    uint32_t dst = APP_START + p * PAGE, src = STAGING_START + p * PAGE;
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Een; while (NRF_NVMC->READY == 0) {}
    NRF_NVMC->ERASEPAGE = dst;              while (NRF_NVMC->READY == 0) {}
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen; while (NRF_NVMC->READY == 0) {}
    for (uint32_t w = 0; w < PAGE / 4; w++) {
      *(volatile uint32_t*)(dst + 4 * w) = *(volatile const uint32_t*)(src + 4 * w);
      while (NRF_NVMC->READY == 0) {}
    }
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren; while (NRF_NVMC->READY == 0) {}
  }
  if (settings) {
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Een; while (NRF_NVMC->READY == 0) {}
    NRF_NVMC->ERASEPAGE = SETTINGS_ADDR;    while (NRF_NVMC->READY == 0) {}
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen; while (NRF_NVMC->READY == 0) {}
    for (uint32_t w = 0; w < PAGE / 4; w++) {
      *(volatile uint32_t*)(SETTINGS_ADDR + 4 * w) = ((volatile const uint32_t*)settings)[w];
      while (NRF_NVMC->READY == 0) {}
    }
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren; while (NRF_NVMC->READY == 0) {}
  }
  __DSB();
  SCB->AIRCR = (0x5FAUL << SCB_AIRCR_VECTKEY_Pos) | SCB_AIRCR_SYSRESETREQ_Msk;
  __DSB();
  for (;;) {}
}
#endif

static bool pageIsErased(uint32_t a) {
  const uint32_t* w = (const uint32_t*)flashPtr(a);
  for (uint32_t i = 0; i < PAGE / 4; i++) if (w[i] != 0xFFFFFFFFu) return false;
  return true;
}

// CRC-32 (same as zlib and the browser), 16-entry table
static uint32_t crc32Update(uint32_t crc, const uint8_t* p, uint32_t n) {
  static const uint32_t T[16] = {
    0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
    0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C };
  crc = ~crc;
  while (n--) { crc ^= *p++; crc = (crc >> 4) ^ T[crc & 15]; crc = (crc >> 4) ^ T[crc & 15]; }
  return ~crc;
}

// ---------------- notifications ----------------
static void notify(const uint8_t* b, int n) { ctrlChar.writeValue(b, n); }
static void put32(uint8_t* b, uint32_t v) { b[0] = v; b[1] = v >> 8; b[2] = v >> 16; b[3] = v >> 24; }
static uint32_t get32(const uint8_t* b) { return b[0] | (b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24); }
static void sendAck() { uint8_t b[5] = {'K'}; put32(b + 1, expected); notify(b, 5); }
static void sendErr(uint8_t code) { uint8_t b[2] = {'E', code}; notify(b, 2); }

// ---------------- commands ----------------
static void onCtrl(BLEDevice, BLECharacteristic c) {
  const uint8_t* v = c.value();
  int n = c.valueLength();
  if (n < 1) return;
  switch (v[0]) {
    case 'B':                                       // begin: size + CRC32
      if (n < 9) { pendingErr = E_STATE; return; }
      if (state == APPLYING) { pendingErr = E_STATE; return; }
      imgSize = get32(v + 1); imgCrc = get32(v + 5);
      if (imgSize == 0 || imgSize > MAX_IMAGE) { state = IDLE; pendingErr = E_TOO_BIG; return; }
      padSize = (imgSize + 15) & ~15u;
      expected = 0; erasePage = 0; eraseSlices = 0;
      state = ERASING;
      break;
    case 'Q':                                       // where are you at?
      wantAck = true;
      break;
    case 'V':                                       // check the CRC
      if (state != RECEIVING || expected < padSize) { pendingErr = E_STATE; return; }
      crcPos = 0; crcRun = 0; state = VERIFYING;
      break;
    case 'A':                                       // apply and reboot
      if (state != VERIFIED) { pendingErr = E_STATE; return; }
      state = APPLYING; pendingApplyAck = true; applyAtMs = millis() + 400;
      break;
    case 'X':                                       // abort
      if (state != APPLYING) state = IDLE;
      break;
  }
}

static void onData(BLEDevice, BLECharacteristic c) {
  if (state != RECEIVING || c.valueLength() < 20) return;
  const uint8_t* v = c.value();
  uint32_t off = get32(v);
  if (off != expected || off + 16 > padSize) return;   // lost or repeated packet: the browser resumes from 'K'
  flashWrite16(STAGING_START + off, v + 4);
  expected += 16;
}

void begin() {
  service.addCharacteristic(ctrlChar);
  service.addCharacteristic(dataChar);
  ctrlChar.setEventHandler(BLEWritten, onCtrl);
  dataChar.setEventHandler(BLEWritten, onData);
}

bool busy() { return state != IDLE && state != VERIFIED; }
uint32_t maxImageSize() { return MAX_IMAGE; }

static uint8_t settingsCopy[PAGE];

static void apply() {
  // If the app was uploaded over serial (Arduino IDE) the bootloader knows its CRC16:
  // it would no longer match the new firmware. Set crc = 0, which tells the bootloader
  // "don't check". With empty settings, or settings already at 0, nothing is touched.
  const uint8_t* s = flashPtr(SETTINGS_ADDR);
  uint16_t bank0 = s[0] | (s[1] << 8), crc16 = s[2] | (s[3] << 8);
  const uint8_t* fix = nullptr;
  if (bank0 == 0x0001 && crc16 != 0) {
    memcpy(settingsCopy, s, PAGE);
    settingsCopy[2] = settingsCopy[3] = 0;          // bank_0_crc
    put32(settingsCopy + 8, imgSize);               // bank_0_size
    fix = settingsCopy;
  }
#ifndef DAPO_HOST_TEST
  __disable_irq();
  MPU->CTRL = 0;                                    // RAM must be allowed to execute code
#endif
  swapAndReset(padSize, fix);
}

void poll() {
  if (pendingErr) { sendErr(pendingErr); pendingErr = 0; }

  if (state == ERASING) {
    uint32_t a = STAGING_START + erasePage * PAGE;
    if (erasePage * PAGE >= padSize) {
      state = RECEIVING; sendAck();                 // ready to receive from offset 0
    } else if (eraseSlices == 0 && pageIsErased(a)) {
      erasePage++;                                  // already blank: skip
    } else {
      flashEraseSlice(a);
      if (++eraseSlices >= 10) {
        if (pageIsErased(a)) { erasePage++; eraseSlices = 0; }
        else if (eraseSlices > 30) { state = IDLE; sendErr(E_FLASH); }
      }
    }
  }

  if (state == VERIFYING) {                         // CRC in 16 KB chunks, so Bluetooth is not blocked
    uint32_t n = imgSize - crcPos; if (n > 16384) n = 16384;
    crcRun = crc32Update(crcRun, flashPtr(STAGING_START + crcPos), n);
    crcPos += n;
    if (crcPos >= imgSize) {
      verifyOk = (crcRun == imgCrc);
      state = verifyOk ? VERIFIED : IDLE;
      pendingVerify = true;
    }
  }
  if (pendingVerify) {
    uint8_t b[6] = {'V', (uint8_t)verifyOk}; put32(b + 2, crcRun); notify(b, 6);
    pendingVerify = false;
  }

  if (wantAck) { wantAck = false; sendAck(); }

  if (state == APPLYING) {
    if (pendingApplyAck) { uint8_t b[1] = {'A'}; notify(b, 1); pendingApplyAck = false; }
    if ((int32_t)(millis() - applyAtMs) >= 0) apply();
  }
}

#ifdef DAPO_HOST_TEST
BLECharacteristic& test_ctrl() { return ctrlChar; }
BLECharacteristic& test_data() { return dataChar; }
void reset_for_test() { state = IDLE; pendingErr = 0; pendingVerify = false; pendingApplyAck = false; wantAck = false; g_swapCalled = false; }
#endif

void enterBootloaderOta() {
#ifndef DAPO_HOST_TEST
  NRF_POWER->GPREGRET = 0xA8;                       // DFU_MAGIC_OTA_RESET of the Adafruit bootloader
  NVIC_SystemReset();
#endif
}

}  // namespace dapo_ota
