#pragma once

/*
  WheelStat - src/platform/Platform.h
  ===========================================================================
  The few things that differ between microcontroller families, behind one
  set of functions: buses, the GPS serial port, the filesystems, the ADC,
  random numbers, restarting, and the firmware update over WiFi.

  Everything else in the firmware - logic, drivers, display, website - is
  plain Arduino and the same everywhere. One file per family implements
  this header, and only the one for the board being built is compiled:
    PlatformEsp32.cpp   ESP32, S2, S3, C3          (Espressif core)
    PlatformRp2040.cpp  Pico W, Pico 2 W           (arduino-pico core)

  Porting to another family with WiFi means writing one more of these and
  a pin block in Config.h.
  ===========================================================================
*/

#include <Arduino.h>
#include <FS.h>

// The Espressif core names the file modes; the arduino-pico one uses the
// plain strings.
#ifndef FILE_READ
  #define FILE_READ "r"
#endif
#ifndef FILE_WRITE
  #define FILE_WRITE "w"
#endif

// Whether the firmware can draw the WiFi QR code: the encoder comes with
// the ESP32 core only. Without it the QR page is simply not there.
#if defined(ARDUINO_ARCH_ESP32)
  #define PLATFORM_HAS_QR 1
#else
  #define PLATFORM_HAS_QR 0
#endif

namespace platform {

// For the serial log and the Settings page: "ESP32-S3", "RP2350"...
const char *chipName();

// I2C on PIN_I2C_SDA/SCL at I2C_CLOCK_HZ.
void i2cBegin();

// SPI on the PIN_SPI_* pins, shared by microSD and SPI display. Safe to call
// twice.
void spiBegin();

// 32 random bits from the chip's hardware generator.
uint32_t randomWord();

void restart();

// --- GPS serial port -----------------------------------------------------------
// The UART the receiver is on, opened on PIN_GPS_RX/TX with a receive
// buffer large enough to survive a web page being served.
Stream &gpsPort();
void gpsOpen(uint32_t baud);
void gpsChangeBaud(uint32_t baud);   // same port, new speed

// --- Storage -------------------------------------------------------------------
// The internal flash: mounted, and formatted on the very first boot.
bool flashBegin();
fs::FS &flash();
uint64_t flashTotalBytes();
uint64_t flashUsedBytes();

// The microSD on PIN_SD_CS, when the board has one (SD_CARD in Config.h).
bool cardBegin();
fs::FS &card();
uint64_t cardTotalBytes();
uint64_t cardUsedBytes();

// --- ADC -----------------------------------------------------------------------
void adcBegin(uint8_t pin);
float pinVolts(uint8_t pin);   // calibrated where the chip allows it

// --- Firmware update over WiFi ---------------------------------------------------
// The first bytes of the uploaded file: true if they look like a firmware
// for THIS chip, so a wrong file is refused before anything is written.
bool isFirmwareImage(const uint8_t *data, size_t size);
bool updateBegin();
bool updateWrite(const uint8_t *data, size_t size);
bool updateEnd();     // checks the image and makes it the one to boot
void updateAbort();

}  // namespace platform
