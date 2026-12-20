#ifdef CROSSPOINT_CICHUANG
#include "ReadingCompanion.h"

#include <Arduino.h>
#include <HalMemory.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>
#include <NimBLEDevice.h>
#include <common/FsApiConstants.h>
#include <esp_random.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <mutex>

#include "util/VocabText.h"

namespace readingCompanion {
namespace {
constexpr char LOG_PATH[] = "/.crosspoint/clippings/reading.tsv";
constexpr uint32_t MAX_LOG = 8 * 1024 * 1024;
constexpr char SERVICE[] = "28a03c01-4c66-4e22-9a18-4a16c1ee1010";
constexpr char DATA[] = "28a03c02-4c66-4e22-9a18-4a16c1ee1010";
constexpr uint32_t ADVERTISE_MS = 45000;
constexpr uint32_t SYNC_MS = 120000;

uint32_t pin = 0;
uint32_t session = 0;
enum class Radio { Waiting, Active, Done };
Radio radio = Radio::Waiting;
uint32_t started = 0;
uint32_t windowStart = 0;
uint32_t pausedAt = 0;
unsigned attempts = 0;
constexpr size_t CACHE_SIZE = 1024;
std::unique_ptr<uint8_t[]> cache;
size_t cached = 0;
uint32_t cacheStart = 0;
uint32_t snapshotSize = 0;
bool haveSize = false;
std::atomic<bool> connected{false};
std::atomic<bool> sentLast{false};
// The render and input tasks can both append. Keep multi-call tail repair atomic with cache reads.
std::mutex journal;

// Only loop touches storage for BLE. The NimBLE host owns Idle and Ready, loop owns Requested.
enum class Slot { Idle, Requested, Ready };
std::atomic<Slot> slot{Slot::Idle};
std::atomic<bool> disconnected{false};
uint32_t offset = 0;
uint16_t capacity = 0;
uint8_t packet[192];
size_t length = 0;

class Channel final : public NimBLECharacteristicCallbacks {
 public:
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo& peer) override {
    const auto value = c->getValue();
    if (!peer.isAuthenticated() || !peer.isEncrypted() || value.size() != 4 || slot.load() != Slot::Idle) return;
    std::memcpy(&offset, value.data(), sizeof(offset));
    capacity = std::min<uint16_t>(sizeof(packet), std::max<uint16_t>(peer.getMTU(), 23) - 2);
    slot.store(Slot::Requested);
  }

  void onRead(NimBLECharacteristic* c, NimBLEConnInfo& peer) override {
    if (peer.isAuthenticated() && peer.isEncrypted() && slot.load() == Slot::Ready) {
      c->setValue(packet, length);
      sentLast.store(offset <= snapshotSize && offset + length - 8 == snapshotSize);
      slot.store(Slot::Idle);
    } else {
      c->setValue("wait");
    }
  }
};

class Lifecycle final : public NimBLEServerCallbacks {
 public:
  void onConnect(NimBLEServer*, NimBLEConnInfo&) override { connected.store(true); }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    connected.store(false);
    disconnected.store(true);
  }
};

Channel channel;
Lifecycle lifecycle;

bool fillCache() {
  if (haveSize && (offset >= snapshotSize || (offset >= cacheStart && offset - cacheStart < cached))) return true;
  HalFile file = Storage.open(LOG_PATH, O_RDONLY);
  if (!file && Storage.exists(LOG_PATH)) return false;
  if (!haveSize) {
    snapshotSize = file ? file.fileSize() : 0;
    if (snapshotSize > MAX_LOG) return false;
    haveSize = true;
  }
  if (offset >= snapshotSize) return true;
  cached = 0;
  const auto size = std::min<size_t>(CACHE_SIZE, snapshotSize - offset);
  if (!file || !file.seek(offset) || file.read(cache.get(), size) != static_cast<int>(size)) return false;
  cacheStart = offset;
  cached = size;
  return true;
}

void preparePacket() {
  std::unique_lock<std::mutex> guard(journal, std::try_to_lock);
  if (!guard.owns_lock()) return;
  const bool ok = fillCache();
  guard.unlock();
  const uint32_t size = ok ? snapshotSize : UINT32_MAX;
  const size_t count = ok && offset < size ? std::min<size_t>(capacity - 8, cached - (offset - cacheStart)) : 0;
  std::memcpy(packet, &offset, 4);
  std::memcpy(packet + 4, &size, 4);
  if (count) std::memcpy(packet + 8, cache.get() + (offset - cacheStart), count);
  length = count + 8;
  slot.store(Slot::Ready);
}

bool advertise() {
  auto* server = NimBLEDevice::createServer();
  if (!server) return false;
  server->setCallbacks(&lifecycle, false);
  auto* service = server->createService(SERVICE);
  if (!service) return false;
  using P = NIMBLE_PROPERTY;
  constexpr auto flags = P::READ | P::READ_ENC | P::READ_AUTHEN | P::WRITE | P::WRITE_ENC | P::WRITE_AUTHEN;
  auto* c = service->createCharacteristic(DATA, flags, sizeof(packet));
  if (!c) return false;
  c->setCallbacks(&channel);
  if (!server->start()) return false;
  auto* ad = NimBLEDevice::getAdvertising();
  return ad && ad->addServiceUUID(SERVICE) && ad->setName("CiChuang") && ad->start(ADVERTISE_MS);
}
}  // namespace

void begin() {
  if (!Storage.exists("/cichuang.txt")) return;
  HalFile config = Storage.open("/cichuang.txt", O_RDONLY);
  if (!config || config.fileSize() < 6 || config.fileSize() > 8) return;
  uint32_t code = 0;
  for (int i = 0; i < 6; ++i) {
    uint8_t c = 0;
    if (config.read(&c, 1) != 1) return;
    if (c < '0' || c > '9') return;
    code = code * 10 + c - '0';
  }
  for (size_t i = 6; i < config.fileSize(); ++i) {
    uint8_t c = 0;
    if (config.read(&c, 1) != 1 || (c != '\n' && c != '\r')) return;
  }
  if (code < 100000 || code == 123456) return;
  Storage.mkdir("/.crosspoint");
  Storage.mkdir("/.crosspoint/clippings");
  session = esp_random();
  pin = code;
}

bool enabled() { return pin != 0; }

bool active() { return radio == Radio::Active; }

bool pause() {
  if (!active()) return true;
  if (!NimBLEDevice::deinit(false)) return false;
  NimBLEDevice::deinit(true);
  cache.reset();
  pausedAt = millis();
  radio = sentLast.load() ? Radio::Done : Radio::Waiting;
  return true;
}

bool stop() {
  if (!pause()) return false;
  radio = Radio::Done;
  return true;
}

void tick(const bool allowed, void (*boost)()) {
  if (!enabled() || radio == Radio::Done) return;
  if (attempts && millis() - windowStart >= SYNC_MS) {
    stop();
    return;
  }
  if (active()) {
    if (!allowed || disconnected.load() || (millis() - started >= ADVERTISE_MS && !connected.load())) {
      pause();
    } else if (slot.load() == Slot::Requested) {
      preparePacket();
    }
    return;
  }
  if (!allowed || attempts >= 3 || (attempts && millis() - pausedAt < 3000)) return;
  if (attempts == 0) windowStart = millis();
  ++attempts;
  pausedAt = millis();
  const auto heap = HalMemory::getInternalHeap();
  if (heap.freeBytes < 80000 || heap.largestBlockBytes < 32768 || NimBLEDevice::isInitialized()) return;
  cache = makeUniqueNoThrow<uint8_t[]>(CACHE_SIZE);
  if (!cache) return;
  boost();
  cached = 0;
  haveSize = false;
  disconnected.store(false);
  connected.store(false);
  sentLast.store(false);
  slot.store(Slot::Idle);
  if (!NimBLEDevice::init("Cichuang")) {
    cache.reset();
    return;
  }
  radio = Radio::Active;
  started = millis();
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  NimBLEDevice::setSecurityPasskey(pin);
  if (!advertise()) {
    disconnected.store(true);
    pause();
  }
}

bool record(const uint32_t book, const std::string_view title, const uint16_t spine, const uint16_t page,
            const std::string_view word, const std::string_view sentence, const unsigned chars,
            const unsigned seconds) {
  if (!enabled()) return false;
  const auto heap = HalMemory::getDefaultHeap();
  if (heap.freeBytes < 4096 || heap.largestBlockBytes < 1024) return false;
  const auto cleanTitle = vocabText::sanitize(title, 96);
  const auto cleanWord = vocabText::sanitize(word, vocabText::MAX_WORD_BYTES);
  const auto cleanText = vocabText::sanitize(sentence, vocabText::MAX_SENTENCE_BYTES);
  constexpr size_t MAX_LINE = 512;
  auto line = makeUniqueNoThrow<char[]>(MAX_LINE);
  if (!line) return false;
  const auto timestamp = std::time(nullptr);
  const int len = std::snprintf(line.get(), MAX_LINE, "R1\t%08x%08x\t%u\t%08x\t%u\t%u\t%u\t%s\t%s\t%s\t%u\t%u\n",
                                static_cast<unsigned>(esp_random()), static_cast<unsigned>(esp_random()),
                                static_cast<unsigned>(book), static_cast<unsigned>(session),
                                timestamp > 0 ? static_cast<unsigned>(timestamp) : 0U, spine, page, cleanWord.c_str(),
                                cleanText.c_str(), cleanTitle.c_str(), chars, seconds);
  if (len <= 0 || len >= static_cast<int>(MAX_LINE)) return false;
  std::lock_guard<std::mutex> guard(journal);
  HalFile file = Storage.open(LOG_PATH, O_RDWR | O_CREAT | O_AT_END);
  if (!file) return false;
  size_t start = file.fileSize();
  if (start > MAX_LOG) return false;
  if (start) {
    char last = 0;
    if (!file.seek(start - 1) || file.read(&last, 1) != 1) return false;
    if (last != '\n') {
      // Only discard an interrupted final line, never truncate an unrecognised file.
      auto tail = makeUniqueNoThrow<char[]>(MAX_LINE);
      const size_t n = std::min(start, MAX_LINE);
      if (!tail || !file.seek(start - n) || file.read(tail.get(), n) != static_cast<int>(n)) return false;
      size_t end = n;
      while (end && tail[end - 1] != '\n') --end;
      if (!end && start > n) return false;
      start -= n - end;
      if (!file.truncate(start) || !file.seek(start)) return false;
    }
  }
  if (start + len > MAX_LOG) return false;
  if (file.write(line.get(), len) != static_cast<size_t>(len)) {
    if (!file.truncate(start)) {
      LOG_ERR("READ", "Could not undo an interrupted append");
    }
    return false;
  }
  file.flush();
  return true;
}
}  // namespace readingCompanion
#endif
