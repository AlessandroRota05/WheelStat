// Raspberry Pi Pico W (RP2040) and Pico 2 W (RP2350) on the arduino-pico
// core by Earle Philhower, which provides the same WiFi, WebServer,
// DNSServer and LittleFS the ESP32 has.
//
// Differences that matter here:
//   - pins are given to each bus with setRX/setTX/setSDA... before begin();
//   - the GPS is on UART1 (Serial2): UART0 is free, the USB is the monitor;
//   - the firmware update is written into the LittleFS area and copied
//     over the program by the boot code at the next restart, so the
//     filesystem must have room for it (see docs/HARDWARE.md);
//   - the WiFi chip uses GPIO 23, 24, 25 and 29 internally: never use them.

#if defined(ARDUINO_ARCH_RP2040)

#include "Platform.h"

#include <LittleFS.h>
#include <SPI.h>
#include <Updater.h>
#include <Wire.h>

#include "../../Config.h"

#ifdef SD_CARD
#include <SDFS.h>
#endif

namespace platform {

const char *chipName() {
#if defined(PICO_RP2350)
  return "RP2350";
#else
  return "RP2040";
#endif
}

void i2cBegin() {
  Wire.setSDA(PIN_I2C_SDA);
  Wire.setSCL(PIN_I2C_SCL);
  Wire.begin();
  Wire.setClock(I2C_CLOCK_HZ);
}

void spiBegin() {
#if defined(SD_CARD) || defined(DISPLAY_SPI)
  static bool started = false;
  if (started) return;
  SPI.setRX(PIN_SPI_MISO);
  SPI.setTX(PIN_SPI_MOSI);
  SPI.setSCK(PIN_SPI_SCK);
  SPI.begin();
  started = true;
#endif
}

uint32_t randomWord() { return rp2040.hwrand32(); }

void restart() { rp2040.reboot(); }

// --- GPS -----------------------------------------------------------------------

Stream &gpsPort() { return Serial2; }

void gpsOpen(uint32_t baud) {
  Serial2.end();
  Serial2.setRX(PIN_GPS_RX);
  Serial2.setTX(PIN_GPS_TX);
  Serial2.setFIFOSize(2048);   // the default is a few dozen bytes
  Serial2.begin(baud);
}

// No live speed change on this core: close and reopen at the new speed.
void gpsChangeBaud(uint32_t baud) {
  Serial2.end();
  Serial2.begin(baud);
}

// --- Storage -------------------------------------------------------------------

// The core formats the partition by itself if it cannot mount it. Its size
// is the "Flash Size" chosen for the board (docs/HARDWARE.md).
bool flashBegin() { return LittleFS.begin(); }
fs::FS &flash() { return LittleFS; }

uint64_t flashTotalBytes() {
  FSInfo info;
  return LittleFS.info(info) ? info.totalBytes : 0;
}
uint64_t flashUsedBytes() {
  FSInfo info;
  return LittleFS.info(info) ? info.usedBytes : 0;
}

#ifdef SD_CARD
bool cardBegin() {
  spiBegin();
  SDFS.setConfig(SDFSConfig(PIN_SD_CS, SD_SCK_MHZ(20), SPI));
  return SDFS.begin();
}
fs::FS &card() { return SDFS; }
uint64_t cardTotalBytes() {
  FSInfo info;   // 64-bit sizes on this core
  return SDFS.info(info) ? info.totalBytes : 0;
}
uint64_t cardUsedBytes() {
  FSInfo info;
  return SDFS.info(info) ? info.usedBytes : 0;
}
#else
bool cardBegin() { return false; }
fs::FS &card() { return LittleFS; }
uint64_t cardTotalBytes() { return 0; }
uint64_t cardUsedBytes()  { return 0; }
#endif

// --- ADC -----------------------------------------------------------------------

// 12 bits over 0-3.3 V, no factory calibration to apply: a few percent of
// error, plenty to tell 14 V from 0.
void adcBegin(uint8_t pin) {
  (void)pin;
  analogReadResolution(12);
}

float pinVolts(uint8_t pin) { return analogRead(pin) * 3.3f / 4095.0f; }

// --- Firmware update -------------------------------------------------------------

static bool inRam(uint32_t a)   { return a >= 0x20000000 && a <= 0x20082000; }
static bool inFlash(uint32_t a) { return a >= 0x10000000 && a <  0x11000000 && (a & 1); }

static uint32_t word32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

// A program for these chips starts with its vector table: the initial stack
// pointer (in RAM) and the reset handler (in flash, odd because it is Thumb
// code). On the RP2040 the table comes after the 256-byte second-stage boot
// loader, on the RP2350 at the very start. A wrong file - a UF2, a photo,
// a build for the ESP32 - fails this.
bool isFirmwareImage(const uint8_t *data, size_t size) {
#if defined(PICO_RP2350)
  const size_t TABLE = 0;
#else
  const size_t TABLE = 0x100;
#endif
  if (size < TABLE + 8) return false;
  return inRam(word32(data + TABLE)) && inFlash(word32(data + TABLE + 4));
}

// Into the free part of the filesystem: the boot code copies it over the
// program at the next restart, and only if it arrived whole.
bool updateBegin() {
  FSInfo info;
  if (!LittleFS.info(info)) return false;
  return Update.begin(info.totalBytes - info.usedBytes, U_FLASH);
}
bool updateWrite(const uint8_t *data, size_t size) {
  return Update.write(const_cast<uint8_t *>(data), size) == size;
}
bool updateEnd() { return Update.end(true); }
void updateAbort() { Update.end(false); }

}  // namespace platform

#endif  // ARDUINO_ARCH_RP2040
