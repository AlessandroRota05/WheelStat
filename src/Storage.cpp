#include "Storage.h"

#include "../Config.h"
#include "platform/Platform.h"

namespace storage {

static bool mounted = false;
static bool card = false;

bool begin() {
  mounted = platform::flashBegin();
  // The card is tried once, at boot: a card put in later is seen at the
  // next power-up. Hot-plugging during a recording would only add ways to
  // lose it.
  card = platform::cardBegin();
  return mounted;
}

bool ok() { return mounted || card; }

bool ensureMounted() {
  if (!mounted) mounted = platform::flashBegin();
  return ok();
}

bool onCard() { return card; }

const char *name() { return card ? "microSD" : "LittleFS"; }

fs::FS &sessions() { return card ? platform::card() : platform::flash(); }

uint64_t totalBytes() { return card ? platform::cardTotalBytes() : platform::flashTotalBytes(); }
uint64_t usedBytes()  { return card ? platform::cardUsedBytes() : platform::flashUsedBytes(); }
uint64_t freeBytes()  { return totalBytes() - usedBytes(); }

bool readExact(const char *path, void *out, size_t size) {
  if (!mounted) return false;
  File file = platform::flash().open(path, FILE_READ);
  if (!file) return false;
  size_t bytesRead = file.read((uint8_t *)out, size);
  file.close();
  return bytesRead == size;
}

bool writeAll(const char *path, const void *data, size_t size) {
  if (!mounted) return false;
  File file = platform::flash().open(path, FILE_WRITE);
  if (!file) return false;
  size_t written = file.write((const uint8_t *)data, size);
  file.close();
  return written == size;
}

}  // namespace storage
