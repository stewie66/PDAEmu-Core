// A network card for the netBook's PC Card slot.
// Copyright (c) 2026 Stewart Dunn.
//
// It's a Psion Dacom Gold Card, which has an SMC91C9x chip. The later netBook ROMs have its driver
// (ELANE1.PDD). The chip keeps packets in its own memory, and shows 16 registers of one of its four
// banks at a time.
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <deque>
#include <vector>

class NetworkCard {
 public:
  using Frame = std::vector<uint8_t>;

  /// A made-up address, which no real card has. It never leaves the app.
  static constexpr std::array<uint8_t, 6> kAddress = {0x02, 0x50, 0x53, 0x49, 0x4f, 0x4e};
  static constexpr size_t kLargestFrame = 1514;
  static constexpr size_t kSmallestFrame = 60;

  template <class Archive>
  void archiveState(Archive &archive);

  bool isIn() const { return isIn_; }
  void insert() {
    *this = NetworkCard();
    isIn_ = true;
  }

  // The network's side.

  void receive(const uint8_t *bytes, size_t count) {
    // A real network doesn't wait either. Whatever is lost is sent again.
    if (!isIn_ || count > kLargestFrame || waiting_.size() >= kMostWaiting) return;
    Frame frame(bytes, bytes + count);
    if (frame.size() < kSmallestFrame) frame.resize(kSmallestFrame);
    waiting_.push_back(std::move(frame));
  }

  bool takeSent(Frame &frame) {
    if (sent_.empty()) return false;
    frame = std::move(sent_.front());
    sent_.pop_front();
    return true;
  }

  /// Moves what's waiting into the card, as far as there's room.
  void update() {
    while (!waiting_.empty()) {
      if (isReceiving()) {
        if (freePackets() <= kPacketsToSendWith) return;
        store(waiting_.front());
      }
      waiting_.pop_front();
    }
  }

  // The Psion's side.

  bool wantsAttention() const { return isIn_ && (events() & eventMask_) != 0; }

  /// The card's description of itself, and its settings. Only even addresses are used.
  uint8_t readAttribute(uint32_t address) const {
    if (address & 1) return 0xff;
    if (address >= kSettings && address < kSettings + 2 * settings_.size()) {
      return settings_[(address - kSettings) / 2];
    }
    static const std::vector<uint8_t> description = makeDescription();
    return address / 2 < description.size() ? description[address / 2] : 0xff;
  }

  void writeAttribute(uint32_t address, uint8_t value) {
    if (!(address & 1) && address >= kSettings && address < kSettings + 2 * settings_.size()) {
      settings_[(address - kSettings) / 2] = value;
    }
  }

  uint8_t read(uint32_t address) {
    const uint32_t number = address & 15;
    if (number == 14) return bank_;
    if (number == 15) return kMarker;
    if (bank_ == 0 && number == 3) return 0x40;  // The cable is in.
    if (bank_ == 3 && (number == 10 || number == 11)) return kMarker;
    if (bank_ != 2) return registers_[bank_ & 3][number];
    switch (number) {
      case 0:
      case 1: return 0;
      case 2: return packet_;
      case 3: return allocated_;
      case 4: return kNone;
      case 5: return receivedCount_ == 0 ? kNone : received_[0];
      case 6: return pointer_ & 0xff;
      case 7: return pointer_ >> 8;
      case 12: return events();
      case 13: return eventMask_;
      default: {
        const uint8_t value = data();
        movePointer();
        return value;
      }
    }
  }

  void write(uint32_t address, uint8_t value) {
    const uint32_t number = address & 15;
    if (number == 14) bank_ = value & 7;
    if (number >= 14) return;
    if (bank_ == 0 && number == 5 && (value & 0x80)) {
      reset();
      return;
    }
    if (bank_ != 2) {
      registers_[bank_ & 3][number] = value;
      return;
    }
    switch (number) {
      case 0: run(value >> 5); return;
      case 1:
      case 3:
      case 4:
      case 5: return;
      case 2: packet_ = value; return;
      case 6: pointer_ = (pointer_ & 0xff00) | value; return;
      case 7: pointer_ = (pointer_ & 0x00ff) | value << 8; return;
      case 12: latched_ &= ~(value & (kSentEvent | kIdleEvent | kOverrunEvent)); return;
      case 13: eventMask_ = value; return;
      default:
        data() = value;
        movePointer();
    }
  }

 private:
  static constexpr uint32_t kSettings = 0x200;
  static constexpr uint8_t kMarker = 0x33;
  static constexpr uint8_t kNone = 0x80;
  static constexpr int kPackets = 16;
  static constexpr int kPacketSize = 2048;
  /// Received packets leave this many free.
  static constexpr int kPacketsToSendWith = 3;
  static constexpr size_t kMostWaiting = 64;

  static constexpr uint8_t kReceivedEvent = 0x01;
  static constexpr uint8_t kSentEvent = 0x02;
  static constexpr uint8_t kIdleEvent = 0x04;
  static constexpr uint8_t kAllocatedEvent = 0x08;
  static constexpr uint8_t kOverrunEvent = 0x10;

  static std::vector<uint8_t> makeDescription() {
    std::vector<uint8_t> bytes = {
        0x01, 0x03, 0x00, 0x00, 0xff,  // No memory
        0x15, 0x15, 0x05, 0x00, 'P', 's', 'i', 'o', 'n', 0, 'D', 'a', 'c', 'o', 'm', 0,
        'G', 'o', 'l', 'd', 0, 0, 0xff,
        0x20, 0x04, 0x6c, 0x01, 0x01, 0x00,        // The maker, which the driver looks for
        0x21, 0x02, 0x06, 0x00,                    // A network card
        0x1a, 0x05, 0x01, 0x01, 0x00, 0x02, 0x0f,  // Where the settings are
        0x1b, 0x0d, 0xc1, 0x41, 0x89, 0x06, 0xad, 0x50, 0x5d, 0xea, 0x60, 0x00, 0x00, 0x0f,
        0x00,                                      // Sixteen registers
        0x90, 0x08, 0x00, 0x00};
    bytes.insert(bytes.end(), kAddress.begin(), kAddress.end());
    bytes.insert(bytes.end(), {0x14, 0x00, 0xff});
    return bytes;
  }

  uint8_t events() const { return latched_ | (receivedCount_ == 0 ? 0 : kReceivedEvent); }
  bool isReceiving() const { return registers_[0][5] & 0x01; }

  int freePackets() const {
    int count = 0;
    for (const bool isUsed : isUsed_) count += !isUsed;
    return count;
  }

  int allocate() {
    for (int packet = 0; packet < kPackets; packet++) {
      if (isUsed_[packet]) continue;
      isUsed_[packet] = true;
      return packet;
    }
    return -1;
  }

  void allocateToSend() {
    const int packet = allocate();
    isWaitingToAllocate_ = packet < 0;
    allocated_ = packet < 0 ? kNone : packet;
    if (packet >= 0) latched_ |= kAllocatedEvent;
  }

  void release(int packet) {
    isUsed_[packet] = false;
    if (isWaitingToAllocate_) allocateToSend();
    update();
  }

  void dropFirstReceived() {
    if (receivedCount_ == 0) return;
    receivedCount_--;
    std::memmove(received_.data(), received_.data() + 1, receivedCount_);
  }

  void clearPackets() {
    isUsed_ = {};
    receivedCount_ = 0;
    allocated_ = kNone;
    isWaitingToAllocate_ = false;
  }

  void reset() {
    registers_ = {};
    clearPackets();
    packet_ = 0;
    latched_ = kIdleEvent;
    eventMask_ = 0;
    pointer_ = 0;
    bank_ = 0;
  }

  void run(uint8_t command) {
    switch (command) {
      case 1: allocateToSend(); return;
      case 2: clearPackets(); return;
      case 3: dropFirstReceived(); return;
      case 4: {
        if (receivedCount_ == 0) return;
        const int packet = received_[0];
        dropFirstReceived();
        release(packet);
        return;
      }
      case 5: release(packet_ & 15); return;
      case 6: send(packet_ & 15); return;
      default: return;
    }
  }

  /// A packet in the card has its status, its length with everything around it, and then the frame.
  /// The last byte says whether the one before it counts.
  void store(const Frame &frame) {
    const int packet = allocate();
    const size_t count = frame.size();
    const bool isOdd = count & 1;
    const uint16_t status = (isOdd ? 0x1000 : 0) | (frame[0] & 1 ? 0x4000 : 0);
    const uint16_t length = static_cast<uint16_t>((count & ~size_t{1}) + 6);
    uint8_t *bytes = packets_[packet].data();
    bytes[0] = status & 0xff;
    bytes[1] = status >> 8;
    bytes[2] = length & 0xff;
    bytes[3] = length >> 8;
    std::memcpy(bytes + 4, frame.data(), count);
    if (isOdd) {
      bytes[4 + count] = 0x20;
    } else {
      bytes[4 + count] = 0;
      bytes[5 + count] = 0;
    }
    received_[receivedCount_++] = packet;
  }

  void send(int packet) {
    uint8_t *bytes = packets_[packet].data();
    const int length = bytes[2] | (bytes[3] & 7) << 8;
    int count = length - 6;
    if (count > 0 && (bytes[5 + count] & 0x20)) count++;
    if (count > 0 && count <= static_cast<int>(kLargestFrame) && sent_.size() < kMostWaiting) {
      sent_.emplace_back(bytes + 4, bytes + 4 + count);
      if (sent_.back().size() < kSmallestFrame) sent_.back().resize(kSmallestFrame);
    }
    bytes[0] = 1;  // It went well.
    bytes[1] = 0;
    latched_ |= kIdleEvent;
    const bool releasesItself = registers_[1][13] & 0x08;
    if (releasesItself) {
      release(packet);
    } else {
      latched_ |= kSentEvent;
    }
  }

  uint8_t &data() {
    const bool isReceived = pointer_ & 0x8000;
    const int packet = isReceived ? (receivedCount_ == 0 ? 0 : received_[0]) : packet_ & 15;
    return packets_[packet][pointer_ & (kPacketSize - 1)];
  }

  void movePointer() {
    if (!(pointer_ & 0x4000)) return;
    pointer_ = (pointer_ & ~(kPacketSize - 1)) | ((pointer_ + 1) & (kPacketSize - 1));
  }

  bool isIn_ = false;
  std::array<uint8_t, 32> settings_ = {};
  std::array<std::array<uint8_t, 16>, 4> registers_ = {};
  std::array<std::array<uint8_t, kPacketSize>, kPackets> packets_ = {};
  std::array<bool, kPackets> isUsed_ = {};
  /// The packets waiting for the Psion, the oldest first.
  std::array<uint8_t, kPackets> received_ = {};
  uint8_t receivedCount_ = 0;
  uint8_t bank_ = 0;
  uint8_t packet_ = 0;
  uint8_t allocated_ = kNone;
  bool isWaitingToAllocate_ = false;
  uint8_t latched_ = 0;
  uint8_t eventMask_ = 0;
  uint16_t pointer_ = 0;
  /// On their way in and out. They aren't saved, because the network forgets its connections too.
  std::deque<Frame> waiting_;
  std::deque<Frame> sent_;
};
