// The Espressif ESP32 family (classic, S2, S3, C3) on the Espressif core.

#if defined(ARDUINO_ARCH_ESP32)

#include "Platform.h"

#include <LittleFS.h>
#include <SPI.h>
#include <Update.h>
#include <Wire.h>
#include <esp_random.h>

#include "../../Config.h"

#ifdef SD_CARD
#include <SD.h>
#endif

namespace platform {

const char *chipName() {
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  return "ESP32-S3";
#elif defined(CONFIG_IDF_TARGET_ESP32S2)
  return "ESP32-S2";
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  return "ESP32-C3";
#else
  return "ESP32";
#endif
}

void i2cBegin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(I2C_CLOCK_HZ);
}

void spiBegin() {
#if defined(SD_CARD) || defined(DISPLAY_SPI)
  static bool started = false;
  if (started) return;
  SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI);
  started = true;
#endif
}

uint32_t randomWord() { return esp_random(); }

void restart() { ESP.restart(); }

// --- GPS -----------------------------------------------------------------------

// Which UART depends on the chip: the C3 and S2 have two instead of three,
// and 0 is always taken by the serial monitor.
static HardwareSerial gpsUart(GPS_UART_NUM);

Stream &gpsPort() { return gpsUart; }

void gpsOpen(uint32_t baud) {
  static bool sized = false;
  if (!sized) {   // the buffer size only takes effect before the first begin()
    gpsUart.setRxBufferSize(2048);
    sized = true;
  }
  gpsUart.begin(baud, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
}

void gpsChangeBaud(uint32_t baud) { gpsUart.updateBaudRate(baud); }

// --- Storage -------------------------------------------------------------------

bool flashBegin() { return LittleFS.begin(true); }   // true: format if not initialised yet
fs::FS &flash() { return LittleFS; }
uint64_t flashTotalBytes() { return LittleFS.totalBytes(); }
uint64_t flashUsedBytes()  { return LittleFS.usedBytes(); }

#ifdef SD_CARD
bool cardBegin() {
  spiBegin();
  return SD.begin(PIN_SD_CS, SPI, 20000000) && SD.cardType() != CARD_NONE;
}
fs::FS &card() { return SD; }
uint64_t cardTotalBytes() { return SD.totalBytes(); }
uint64_t cardUsedBytes()  { return SD.usedBytes(); }
#else
bool cardBegin() { return false; }
fs::FS &card() { return LittleFS; }
uint64_t cardTotalBytes() { return 0; }
uint64_t cardUsedBytes()  { return 0; }
#endif

// --- ADC -----------------------------------------------------------------------

// 11 dB: the full 0-3.1 V range.
void adcBegin(uint8_t pin) { analogSetPinAttenuation(pin, ADC_11db); }

// analogReadMilliVolts() applies the chip's factory calibration: the raw
// reading of the ESP32 ADC can be off by 10% or more.
float pinVolts(uint8_t pin) { return analogReadMilliVolts(pin) / 1000.0f; }

// --- Firmware update -------------------------------------------------------------

// The first bytes of an ESP32 application image: the image magic, the chip
// it was built for, and the marker of the application descriptor - which a
// bootloader or a "merged" image of the whole flash does not have there.
bool isFirmwareImage(const uint8_t *data, size_t size) {
  constexpr size_t   CHIP_ID_OFFSET  = 12;
  constexpr size_t   APP_DESC_OFFSET = 32;
  constexpr uint8_t  IMAGE_MAGIC     = 0xE9;
  constexpr uint32_t APP_DESC_MAGIC  = 0xABCD5432;

  if (size < APP_DESC_OFFSET + 4 || data[0] != IMAGE_MAGIC) return false;
  uint16_t chipId = data[CHIP_ID_OFFSET] | (data[CHIP_ID_OFFSET + 1] << 8);
  uint32_t marker = (uint32_t)data[APP_DESC_OFFSET] | ((uint32_t)data[APP_DESC_OFFSET + 1] << 8) |
                    ((uint32_t)data[APP_DESC_OFFSET + 2] << 16) |
                    ((uint32_t)data[APP_DESC_OFFSET + 3] << 24);
  return chipId == CONFIG_IDF_FIRMWARE_CHIP_ID && marker == APP_DESC_MAGIC;
}

// Into the spare application slot: the running firmware is not touched
// until the new one is whole and checked.
bool updateBegin() { return Update.begin(UPDATE_SIZE_UNKNOWN); }
bool updateWrite(const uint8_t *data, size_t size) {
  return Update.write(const_cast<uint8_t *>(data), size) == size;
}
bool updateEnd() { return Update.end(true); }
void updateAbort() { Update.abort(); }

}  // namespace platform

#endif  // ARDUINO_ARCH_ESP32
