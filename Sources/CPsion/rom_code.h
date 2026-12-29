// Finds parts of EPOC in a ROM, because each version has them at different addresses.
// Copyright (c) 2026 Stewart Dunn.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace RomCode {

constexpr uint32_t kBase = 0x50000000;
/// The kernel is in the first part of every ROM.
constexpr size_t kSearchBytes = 0x100000;

/// An instruction, and which of its bits are the same in every version. Branches and loads differ in
/// how far away their targets are.
struct Word {
  uint32_t value;
  uint32_t mask = 0xffffffff;
};

/// The address of the only place in the ROM with these instructions, or 0.
template <size_t count>
uint32_t find(const uint8_t *rom, size_t size, const Word (&words)[count]) {
  const size_t end = size < kSearchBytes ? size : kSearchBytes;
  uint32_t found = 0;
  for (size_t offset = 0; offset + sizeof(uint32_t) * count <= end; offset += sizeof(uint32_t)) {
    size_t matches = 0;
    while (matches < count) {
      uint32_t word;
      std::memcpy(&word, rom + offset + matches * sizeof(word), sizeof(word));
      if ((word & words[matches].mask) != words[matches].value) break;
      matches++;
    }
    if (matches < count) continue;
    if (found != 0) return 0;
    found = kBase + static_cast<uint32_t>(offset);
  }
  return found;
}

/// Where the kernel's idle thread waits for an interrupt on a StrongARM, for the next 60 bytes.
constexpr Word kStrongArmIdle[] = {
    {0xe59f1000, 0xfffff000}, {0xe3a00001}, {0xe5810000}, {0xe3a01316}, {0xe10f2000},
    {0xe38230c0},             {0xe129f003}, {0xee0f0f52}, {0xe5910000}, {0xee0f0f58},
    {0xe1a00000},             {0xee0f0f51}, {0xe129f002}, {0xe1a0f00e},
};

/// The function that reads the clock. It carries on from the fifth instruction once it has.
constexpr Word kStrongArmClock[] = {
    {0xe92d4010}, {0xe24dd004}, {0xe1a04000}, {0xeb000000, 0xff000000}, {0xe58d0000},
    {0xe5840000}, {0xe28dd004}, {0xe8bd8010}, {0xe92d4010},
};
constexpr uint32_t kStrongArmClockReturn = 4 * sizeof(uint32_t);

/// The same in a Series 5mx or Revo, with the end of the function before it. That has the address of a
/// variable, which is 0x80 further on in a Revo.
constexpr Word kWindermereClock[] = {
    {0x80000c10, 0xffffff7f}, {0xe28dd004}, {0xe8bd8010}, {0xe92d4010},
    {0xe1a04000}, {0xeb000000, 0xff000000}, {0xe5840000}, {0xe8bd8010},
};
constexpr uint32_t kWindermereClockReturn = 6 * sizeof(uint32_t);

/// The function that looks for missed alarms and a new day, after EPOC wakes. It carries on from the
/// eighth instruction once it has the time.
constexpr Word kMissedAlarms[] = {
    {0xe92d4070}, {0xe24dd004}, {0xe1a05000}, {0xe5953010},
    {0xe3530000}, {0x0a000000, 0xff000000},   {0xeb000000, 0xff000000},
    {0xe58d0000}, {0xe1a06000}, {0xe5953014}, {0xe0634006},
    {0xe3540000}, {0xda000000, 0xff000000},   {0xe2441001}, {0xe5950010},
};
constexpr uint32_t kMissedAlarmsReturn = 7 * sizeof(uint32_t);

/// The kernel's function that adds a key press or another event to its queue.
constexpr Word kAddEvent[] = {
    {0xe92d4070}, {0xe1a06000}, {0xe3e04008}, {0xeb000000, 0xff000000}, {0xeb000000, 0xff000000},
    {0xeb000000, 0xff000000},   {0xe59f3000, 0xfffff000}, {0xe5933000}, {0xe2835010},
};

/// The end of the kernel's function that puts a StrongARM to sleep, which waits at the fourth
/// instruction. The Psion carries on after it once it wakes.
constexpr Word kSleep[] = {
    {0xe59f1000, 0xfffff000}, {0xe3a00001}, {0xe5810000}, {0xeafffffe}, {0xe3a000db}, {0xe129f000},
};
constexpr uint32_t kSleepWait = 3 * sizeof(uint32_t);

}  // namespace RomCode
