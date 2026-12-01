// Firmware update over Bluetooth (OTA), usable from the browser.
//
// The XIAO bootloader already has a Bluetooth update, but Chrome blocks its service
// (Nordic Legacy DFU is on the Web Bluetooth blocklist). This is our own service:
//   1. the new firmware lands in a second flash area (staging)
//   2. the CRC32 of the received image is checked
//   3. a small function running from RAM copies the staging area over the app and reboots
// If anything goes wrong the board can always be recovered over USB: double-tap reset →
// the XIAO-SENSE drive appears → drag the .uf2 file onto it.
//
// Flash map (nRF52840, Seeed mbed core):
//   0x00000 – 0x27000  MBR + SoftDevice space (left to the bootloader)
//   0x27000 – 0x8A000  app (max 396 KB)
//   0x8A000 – 0xED000  staging for the update (same size)
//   0xF4000 – …        Adafruit bootloader, settings at 0xFF000
//
// Protocol: see docs/data-protocol.md, section "Firmware update over Bluetooth (OTA)".
#pragma once
#include <Arduino.h>
#include <ArduinoBLE.h>

namespace dapo_ota {

extern BLEService service;

// adds the characteristics to the service: call it before BLE.addService(dapo_ota::service)
void begin();
// call on every loop() pass: sliced erase, notifications, apply
void poll();
// true while an update is in progress (best to pause the IMU streaming)
bool busy();
// maximum size of a firmware image that can arrive over Bluetooth
uint32_t maxImageSize();
// reboots into the bootloader in OTA mode (for nRF Connect / Bluefruit Connect on a phone)
void enterBootloaderOta();

}  // namespace dapo_ota
