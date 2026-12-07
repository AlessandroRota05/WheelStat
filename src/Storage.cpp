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

// Asking how full the storage is walks the whole filesystem (LittleFS) or
// the allocation table (FAT): far too slow for the storage page, redrawn ten
// times a second, and the loop would stop reading the IMU meanwhile. The
// answer is kept for a few seconds, and dropped whenever files come or go.
constexpr uint32_t STATS_MAX_AGE_MS = 5000;

static uint64_t cachedTotal = 0;
static uint64_t cachedUsed  = 0;
static uint32_t statsTakenAt = 0;
static bool     statsValid = false;

static void refreshStats() {
  if (statsValid && millis() - statsTakenAt < STATS_MAX_AGE_MS) return;
  cachedTotal  = card ? platform::cardTotalBytes() : platform::flashTotalBytes();
  cachedUsed   = card ? platform::cardUsedBytes() : platform::flashUsedBytes();
  statsTakenAt = millis();
  statsValid   = true;
}

uint64_t totalBytes() { refreshStats(); return cachedTotal; }
uint64_t usedBytes()  { refreshStats(); return cachedUsed; }
uint64_t freeBytes() {
  refreshStats();
  return cachedTotal > cachedUsed ? cachedTotal - cachedUsed : 0;
}

void invalidateStats() { statsValid = false; }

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
