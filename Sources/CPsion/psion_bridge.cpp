// C interface to the emulator core, for Swift.
// Copyright (c) 2026 Stewart Dunn.
#include "psion_bridge.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <memory>
#include <new>
#include <vector>

#include "core/revo.h"
#include "core/series3c.h"
#include "core/series7.h"
#include "core/windermere.h"
#include "rom_code.h"

struct PsionMachineRef {
  PsionMachineModel model;
  /// One of these is the machine.
  std::unique_ptr<Series7::Emulator> strongArm;
  std::unique_ptr<Windermere::Emulator> windermere;
  std::unique_ptr<Series3c::Emulator> series3;

  std::vector<uint8_t> rom;
  std::vector<uint8_t> current;
  std::vector<uint8_t> last;
  int64_t frameCycles = 0;
  uint32_t idleCode = 0;
  bool hasClicks = false;

  /// What every kind of machine has in common.
  EmuBase &base() {
    if (series3) return *series3;
    return strongArm ? static_cast<EmuBase &>(*strongArm) : static_cast<EmuBase &>(*windermere);
  }
  const EmuBase &base() const { return const_cast<PsionMachineRef *>(this)->base(); }

  /// Calls something that each kind has its own version of.
  template <class Action>
  auto with(Action action) const {
    if (series3) return action(*series3);
    return strongArm ? action(*strongArm) : action(*windermere);
  }
};

namespace {
/// Where EPOC keeps the choices in Control panel, Sound, the same in every version. Each is a word,
/// 0 for off.
constexpr uint32_t kKeyClicksOn = 0x400001f4;
constexpr uint32_t kScreenClicksOn = 0x40000200;
constexpr uint32_t kSoundsOn = 0x40000218;

/// A netBook's own ROM, which only loads the system, so the emulator does that instead.
constexpr size_t kNetBookBootRomSize = 2 * 1024 * 1024;
/// What comes before the system in a netBook's OS.IMG.
constexpr size_t kNetBookHeaderSize = 256;

/// A Series 3mx's ROM. A few bytes from its end is the jump to where it starts, and the version of
/// its operating system is at the end: 6.16f is 0x616F. Other machines' versions start with another
/// digit.
constexpr size_t kSeries3mxRomSize = 2 * 1024 * 1024;
constexpr uint8_t kSeries3Start[] = {0xEA, 0x00, 0x00, 0x00, 0xA0};
constexpr int kSeries3mxMajorVersion = 6;
constexpr int32_t kSeries3mxClockSpeed = 27'648'000;
/// A Siena's ROM is the same at its end, with version 4.20f for one.
constexpr size_t kSienaRomSize = 1024 * 1024;
constexpr int kSienaMajorVersion = 4;
constexpr size_t kSienaRamSize = 512 * 1024;
/// The slot for the memory pack that's disk A.
constexpr int kPackSlot = 0;
constexpr int kRamPack = static_cast<int>(PsionSSD::Type::Ram);

/// The names a Revo's ROM gives the machine. No other machine's ROM has them.
constexpr char kRevoNames[] = "REVO-PRO\0\0\0\0REVO";

/// The kernel's variables, found by tracing it.
struct KernelVariables {
  uint32_t schedulerLock;
  uint32_t eventQueueHead;
  uint32_t eventQueueTail;
  uint32_t eventRequest;
};
constexpr KernelVariables kStrongArmVariables = {0x800007f0, 0x80000b54, 0x80000b58, 0x80000b68};
constexpr KernelVariables kSeries5mxVariables = {0x80000854, 0x80000bbc, 0x80000bc0, 0x80000bd0};
constexpr KernelVariables kRevoVariables = {0x800008d4, 0x80000c3c, 0x80000c40, 0x80000c50};

const KernelVariables &kernelVariables(const PsionMachineRef *machine) {
  if (machine->strongArm) return kStrongArmVariables;
  return machine->model == PSION_REVO ? kRevoVariables : kSeries5mxVariables;
}

uint32_t readWord(PsionMachineRef *machine, uint32_t address) {
  return machine->base().readVirtualDebug(address, ARM710::V32).value_or(0);
}

/// The serial port EPOC's Remote Link uses.
int linkPort(const PsionMachineRef *machine) { return machine->strongArm ? 3 : 2; }

/// The part of the ROM file that the machine sees.
const uint8_t *visibleRom(const PsionMachineRef *machine) {
  return machine->rom.data() + (machine->model == PSION_NETBOOK ? kNetBookHeaderSize : 0);
}

size_t visibleRomSize(const PsionMachineRef *machine) {
  return machine->rom.size() - (machine->model == PSION_NETBOOK ? kNetBookHeaderSize : 0);
}

bool start(PsionMachineRef *machine) {
  auto &rom = machine->rom;
  if (machine->series3) {
    machine->series3->loadROM(rom.data(), rom.size());
    return true;
  }
  if (machine->windermere) {
    machine->windermere->loadROM(rom.data(), rom.size());
    machine->windermere->serialAttachHost(linkPort(machine));
    return true;
  }
  auto &emulator = *machine->strongArm;
  if (machine->model == PSION_SERIES_7) {
    emulator.loadROM(rom.data(), rom.size());
    return true;
  }
  if (rom.size() <= kNetBookHeaderSize) return false;
  std::vector<uint8_t> bootRom(kNetBookBootRomSize);
  emulator.loadROM(bootRom.data(), bootRom.size());
  emulator.executeUntil(1);  // The first run resets the processor, so it has to be before this.
  return emulator.netBookLoadOsFromCard(rom.data(), rom.size());
}

void findCode(PsionMachineRef *machine) {
  if (machine->series3) return;  // The core needs none of it for a Series 3mx or Siena.
  const uint8_t *rom = visibleRom(machine);
  const size_t size = visibleRomSize(machine);
  const uint32_t missedAlarms = RomCode::find(rom, size, RomCode::kMissedAlarms);
  uint32_t clock;
  uint32_t clockReturn;
  if (machine->strongArm) {
    machine->idleCode = RomCode::find(rom, size, RomCode::kStrongArmIdle);
    machine->strongArm->setAddEventCode(RomCode::find(rom, size, RomCode::kAddEvent));
    const uint32_t sleep = RomCode::find(rom, size, RomCode::kSleep);
    if (sleep != 0) machine->strongArm->setSleepCode(sleep + RomCode::kSleepWait);
    clock = RomCode::find(rom, size, RomCode::kStrongArmClock);
    clockReturn = RomCode::kStrongArmClockReturn;
  } else {
    clock = RomCode::find(rom, size, RomCode::kWindermereClock);
    clockReturn = RomCode::kWindermereClockReturn;
  }
  if (clock == 0 || missedAlarms == 0) return;
  clock += clockReturn;
  const uint32_t afterClock = missedAlarms + RomCode::kMissedAlarmsReturn;
  if (machine->strongArm) {
    machine->strongArm->setClockCode(clock, afterClock);
  } else {
    machine->windermere->setClockCode(clock, afterClock);
  }
}

bool isSeries3(const uint8_t *rom, size_t size, int majorVersion) {
  return std::memcmp(rom + size - 16, kSeries3Start, sizeof(kSeries3Start)) == 0 &&
         rom[size - 3] >> 4 == majorVersion;
}

bool isRevo(const uint8_t *rom, size_t size) {
  const uint8_t *end = rom + std::min(size, RomCode::kSearchBytes);
  return std::search(rom, end, std::begin(kRevoNames), std::end(kRevoNames)) != end;
}

/// The core makes the clicks, not EPOC, so it has to be told whether EPOC's settings allow them.
void updateClicks(PsionMachineRef *machine, uint32_t setting) {
  if (!machine->strongArm) return;  // EPOC makes its own on a Series 5mx.
  machine->strongArm->setHostClicks(machine->hasClicks && readWord(machine, kSoundsOn) != 0 &&
                                    readWord(machine, setting) != 0);
}
}  // namespace

bool psion_identify_rom(const uint8_t *rom, size_t size, PsionMachineModel *model) {
  constexpr char kNetBookMarker[] = "EPOCARM ROM";
  constexpr size_t kSeries7Size = 16 * 1024 * 1024;
  constexpr size_t kSmallestSeries5mxSize = 10'000'000;

  if (size > kNetBookHeaderSize &&
      std::memcmp(rom, kNetBookMarker, sizeof(kNetBookMarker) - 1) == 0) {
    *model = PSION_NETBOOK;
    return RomCode::find(rom + kNetBookHeaderSize, size - kNetBookHeaderSize,
                         RomCode::kStrongArmIdle) != 0;
  }
  if (size == kSeries7Size && RomCode::find(rom, size, RomCode::kStrongArmIdle) != 0) {
    *model = PSION_SERIES_7;
    return true;
  }
  if (size == kSeries3mxRomSize &&
      isSeries3(rom, size, kSeries3mxMajorVersion)) {
    *model = PSION_SERIES_3MX;
    return true;
  }
  if (size == kSienaRomSize && isSeries3(rom, size, kSienaMajorVersion)) {
    *model = PSION_SIENA;
    return true;
  }
  if (isRevo(rom, size)) {
    *model = PSION_REVO;
    return RomCode::find(rom, size, RomCode::kWindermereClock) != 0;
  }
  *model = PSION_SERIES_5MX;
  return size >= kSmallestSeries5mxSize &&
         RomCode::find(rom, size, RomCode::kWindermereClock) != 0;
}

PsionMachineRef *psion_create(PsionMachineModel model, const uint8_t *rom, size_t size) try {
  auto machine = std::make_unique<PsionMachineRef>();
  machine->model = model;
  switch (model) {
    case PSION_SERIES_7: machine->strongArm = std::make_unique<Series7::Emulator>(); break;
    case PSION_NETBOOK: machine->strongArm = std::make_unique<Series7::NetBookEmulator>(); break;
    case PSION_SERIES_5MX: machine->windermere = std::make_unique<Windermere::Emulator>(); break;
    case PSION_REVO:
      machine->windermere = std::make_unique<Revo::Emulator>();
      machine->windermere->setVariant(Windermere::Variant::Revo);
      break;
    case PSION_SERIES_3MX: {
      Series3c::Config config;
      config.model = Series3c::Model::Series3mx;
      config.displayName = "Psion Series 3mx";
      config.busClockHz = kSeries3mxClockSpeed;
      machine->series3 = std::make_unique<Series3c::Emulator>(config);
      break;
    }
    case PSION_SIENA: {
      Series3c::Config config;
      config.model = Series3c::Model::Siena;
      config.displayName = "Psion Siena";
      config.lcdWidth = 240;
      config.ramSize = kSienaRamSize;
      config.romSize = kSienaRomSize;
      config.useStrictRamMirror = false;  // Its ROM doesn't start otherwise.
      machine->series3 = std::make_unique<Series3c::Emulator>(config);
      break;
    }
  }
  machine->rom.assign(rom, rom + size);
  auto &emulator = machine->base();
  machine->current.resize(emulator.getLCDWidth() * emulator.getLCDHeight() * 4);
  emulator.setLogger([](const char *) {});
  emulator.setLoggingEnabled(false);
  if (!start(machine.get())) return nullptr;
  findCode(machine.get());
  // EPOC waits for ever for a microphone or speaker that's off, so silence is dealt with in Swift.
  emulator.setHostAudioEnabled(true, true);
  machine->frameCycles = emulator.getClockSpeed() / PSION_FRAMES_PER_SECOND;
  return machine.release();
} catch (const std::bad_alloc &) {
  return nullptr;
}

PsionMachineRef *psion_create_from_ram(PsionMachineModel model, const uint8_t *rom, size_t size,
                                       const uint8_t *ram) {
  auto *machine = psion_create(model, rom, size);
  if (machine) machine->with([&](auto &emulator) { emulator.startFromRam(ram); });
  return machine;
}

void psion_destroy(PsionMachineRef *machine) { delete machine; }

size_t psion_ram_size(PsionMachineModel model) {
  switch (model) {
    case PSION_SERIES_5MX:
    case PSION_REVO: return Windermere::Emulator::kPsionRamSize;
    case PSION_SERIES_3MX: return Series3c::Emulator::kPsionRamSize;
    case PSION_SIENA: return kSienaRamSize;
    case PSION_SERIES_7:
    case PSION_NETBOOK: break;
  }
  return Series7::Emulator::kPsionRamSize;
}

void psion_run_frame(PsionMachineRef *machine) { psion_run_part_frame(machine, 1); }

void psion_run_part_frame(PsionMachineRef *machine, int32_t parts) {
  auto &emulator = machine->base();
  emulator.executeUntil(static_cast<int64_t>(emulator.currentCycles()) +
                        machine->frameCycles / parts);
}

bool psion_run_until_idle(PsionMachineRef *machine) {
  constexpr uint32_t kIdleCodeSize = 60;
  constexpr int kSlices = 64;

  const auto &variables = kernelVariables(machine);
  const auto isWaiting = [&] {
    if (machine->windermere) return machine->windermere->isIdle();
    return machine->base().getRealPC() - machine->idleCode < kIdleCodeSize;
  };
  const auto isIdle = [&] {
    if (machine->series3) return machine->series3->isIdle();
    return isWaiting() && readWord(machine, variables.schedulerLock) == 0 &&
           readWord(machine, variables.eventQueueHead) ==
               readWord(machine, variables.eventQueueTail) &&
           readWord(machine, variables.eventRequest) != 0;
  };
  for (int slice = 0; slice < kSlices; slice++) {
    if (isIdle()) return true;
    psion_run_part_frame(machine, kSlices);
  }
  return isIdle();
}

uint32_t psion_fault_count(const PsionMachineRef *machine) {
  // These machines' processor has no memory protection, so nothing faults.
  return machine->series3 ? 0 : machine->base().getArmCpu()->faultCount;
}

int32_t psion_screen_width(const PsionMachineRef *machine) { return machine->base().getLCDWidth(); }

int32_t psion_screen_height(const PsionMachineRef *machine) {
  return machine->base().getLCDHeight();
}

bool psion_copy_screen(PsionMachineRef *machine, uint8_t *pixels) {
  const size_t rowBytes = psion_screen_width(machine) * 4;
  std::vector<uint8_t *> lines(psion_screen_height(machine));
  for (size_t y = 0; y < lines.size(); y++) lines[y] = machine->current.data() + y * rowBytes;
  machine->base().readLCDIntoBuffer(lines.data(), true);
  if (machine->current == machine->last) return false;
  machine->last = machine->current;
  std::memcpy(pixels, machine->current.data(), machine->current.size());
  return true;
}

void psion_set_key(PsionMachineRef *machine, int32_t key, bool down) {
  if (down) updateClicks(machine, kKeyClicksOn);
  if (machine->series3) {
    if (down && machine->hasClicks) machine->series3->addClick();
    // Its Psion key is where the others have Fn, but the core has a code of its own for it.
    // A Siena has both.
    if (key == EStdKeyLeftFunc && machine->model == PSION_SERIES_3MX) key = EStdKeyLeftAlt;
  }
  machine->base().setKeyboardKey(static_cast<EpocKey>(key), down);
}

void psion_set_pen(PsionMachineRef *machine, int32_t x, int32_t y, bool down) {
  if (machine->series3) return;
  if (down) updateClicks(machine, kScreenClicksOn);
  auto &emulator = machine->base();
  emulator.updateTouchInput(x + emulator.getLCDOffsetX(), y + emulator.getLCDOffsetY(), down);
}

void psion_plug_in_cable(PsionMachineRef *machine, bool isIn) {
  if (machine->series3) {
    // The only port. The core ignores which one it's given.
    if (isIn) {
      machine->series3->serialAttachHost(0);
    } else {
      machine->series3->serialDetachHost(0);
    }
    return;
  }
  if (!machine->windermere) return;
  if (isIn) {
    machine->windermere->serialAttachHost(linkPort(machine));
  } else {
    machine->windermere->serialDetachHost(linkPort(machine));
  }
}

void psion_write_serial(PsionMachineRef *machine, const uint8_t *bytes, size_t count) {
  machine->with([&](auto &emulator) {
    emulator.serialWriteFromHost(linkPort(machine), bytes, count);
  });
}

size_t psion_read_serial(PsionMachineRef *machine, uint8_t *bytes, size_t capacity) {
  return machine->with([&](auto &emulator) {
    return emulator.serialReadToHost(linkPort(machine), bytes, capacity);
  });
}

bool psion_serial_is_waiting(const PsionMachineRef *machine) {
  return machine->series3 && machine->series3->serialIsWaiting();
}

bool psion_is_recording(const PsionMachineRef *machine) {
  return machine->with([](auto &emulator) { return emulator.isRecordingSound(); });
}

bool psion_is_playing(const PsionMachineRef *machine) {
  return machine->with([](auto &emulator) { return emulator.isPlayingSound(); });
}

void psion_write_sound(PsionMachineRef *machine, const int16_t *samples, size_t count) {
  machine->base().writeAudioInput(samples, count);
}

size_t psion_read_sound(PsionMachineRef *machine, int16_t *samples, size_t capacity) {
  return machine->base().readAudioOutput(samples, capacity);
}

void psion_set_clicks(PsionMachineRef *machine, bool on) {
  machine->hasClicks = on;
  if (machine->windermere) machine->windermere->hostClicks = on;
}

double psion_running_time(const PsionMachineRef *machine) {
  const auto &emulator = machine->base();
  return static_cast<double>(emulator.currentCycles()) / emulator.getClockSpeed();
}

void psion_skip_time_when_off(PsionMachineRef *machine, uint32_t seconds) {
  machine->with([&](auto &emulator) { emulator.addRtcSecondsToSleep(seconds); });
}

void psion_copy_ram(const PsionMachineRef *machine, uint8_t *ram) {
  machine->with([&](auto &emulator) { emulator.copyRam(ram); });
}

size_t psion_state_size(PsionMachineRef *machine) {
  return machine->with([&](auto &emulator) {
    return emulator.stateSize(visibleRom(machine), visibleRomSize(machine));
  });
}

void psion_save_state(PsionMachineRef *machine, uint8_t *state) {
  machine->with([&](auto &emulator) {
    emulator.saveState(state, visibleRom(machine), visibleRomSize(machine));
  });
}

PsionMachineRef *psion_create_from_state(PsionMachineModel model, const uint8_t *rom, size_t size,
                                         const uint8_t *state, size_t stateSize) try {
  std::unique_ptr<PsionMachineRef> machine(psion_create(model, rom, size));
  if (!machine) return nullptr;
  const bool isLoaded = machine->with([&](auto &emulator) {
    return emulator.loadState(state, stateSize, visibleRom(machine.get()),
                              visibleRomSize(machine.get()));
  });
  return isLoaded ? machine.release() : nullptr;
} catch (const std::bad_alloc &) {
  return nullptr;
}

bool psion_set_card(PsionMachineRef *machine, const uint8_t *image, size_t size) {
  auto &emulator = machine->base();
  if (machine->series3) return machine->series3->attachSSD(kPackSlot, image, size, kRamPack);
  if (machine->strongArm && emulator.isCardInserted()) {
    return machine->strongArm->updateCardImageInPlace(image, size);
  }
  return emulator.attachCard(image, size);
}

const uint8_t *psion_card(const PsionMachineRef *machine, size_t *size) {
  if (machine->series3) {
    *size = machine->series3->getSSDImageSize(kPackSlot);
    return *size == 0 ? nullptr : machine->series3->getSSDImageData(kPackSlot);
  }
  *size = machine->base().getCardImageSize();
  return *size == 0 ? nullptr : machine->base().getCardImageData();
}

uint32_t psion_card_activity(const PsionMachineRef *machine) {
  if (machine->series3) return machine->series3->ssdWriteCount(kPackSlot);
  const auto stats = machine->base().getCfStats();
  return stats.ataCommands + stats.sectorDrains;
}

bool psion_card_is_busy(const PsionMachineRef *machine) {
  if (machine->series3) return false;  // EPOC writes to a pack a byte at a time.
  const auto stats = machine->base().getCfStats();
  return stats.sectorsLeft > 0 || stats.bufLeft > 0;
}

void psion_insert_network_card(PsionMachineRef *machine) {
  if (machine->model == PSION_NETBOOK) machine->strongArm->networkCard.insert();
}

size_t psion_read_network(PsionMachineRef *machine, uint8_t *frame) {
  static_assert(PSION_LARGEST_FRAME == NetworkCard::kLargestFrame);
  NetworkCard::Frame sent;
  if (!machine->strongArm || !machine->strongArm->networkCard.takeSent(sent)) return 0;
  std::memcpy(frame, sent.data(), sent.size());
  return sent.size();
}

void psion_write_network(PsionMachineRef *machine, const uint8_t *frame, size_t count) {
  if (machine->strongArm) machine->strongArm->networkCard.receive(frame, count);
}
