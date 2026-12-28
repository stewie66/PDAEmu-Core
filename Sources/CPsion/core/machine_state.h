// Saves everything a machine is doing, so that another can carry on from it.
// Copyright (c) 2026 Stewart Dunn.
//
// Each field is kept with its name and size. A machine only loads a file with exactly the fields
// it has, so a file from a core with different ones is refused, not misread.
#pragma once
#include <bitset>
#include <cstdint>
#include <cstring>
#include <deque>
#include <set>
#include <string_view>
#include <type_traits>
#include <vector>

namespace MachineState {

constexpr size_t kPageBytes = 4096;

constexpr uint64_t hash(std::string_view text) {
  uint64_t value = 0xcbf29ce484222325;
  for (const char character : text) {
    value = (value ^ static_cast<uint8_t>(character)) * 0x100000001b3;
  }
  return value;
}

/// Writes fields to memory, or only counts their bytes when there's nowhere to put them.
class Writer {
 public:
  static constexpr bool isReading = false;

  explicit Writer(uint8_t *output) : output_(output) {}

  bool isValid() const { return true; }
  size_t size() const { return size_; }

  void bytes(const char *name, void *data, size_t size) {
    begin(name, size);
    append(data, size);
  }

  /// Memory that starts out holding `original`, of which only the changed parts are kept.
  void changes(const char *name, uint8_t *data, const uint8_t *original, size_t size) {
    std::vector<uint64_t> pages;
    for (size_t page = 0; page < size / kPageBytes; page++) {
      const size_t offset = page * kPageBytes;
      if (std::memcmp(data + offset, original + offset, kPageBytes) != 0) pages.push_back(page);
    }
    vector(name, pages);
    for (const uint64_t page : pages) append(data + page * kPageBytes, kPageBytes);
  }

  template <class Element>
  void vector(const char *name, std::vector<Element> &elements) {
    static_assert(std::is_trivially_copyable_v<Element> && !std::is_same_v<Element, bool>);
    begin(name, elements.size());
    append(elements.data(), elements.size() * sizeof(Element));
  }

 private:
  void begin(const char *name, uint64_t size) {
    const uint64_t header[2] = {hash(name), size};
    append(header, sizeof(header));
  }

  void append(const void *data, size_t size) {
    if (output_ && size > 0) std::memcpy(output_ + size_, data, size);
    size_ += size;
  }

  uint8_t *output_;
  size_t size_ = 0;
};

/// Reads fields back in the order they were written. After a field that isn't the one expected,
/// the file isn't valid and nothing else is read.
class Reader {
 public:
  static constexpr bool isReading = true;

  Reader(const uint8_t *data, size_t size) : next_(data), left_(size) {}

  bool isValid() const { return isValid_; }
  bool isAtEnd() const { return isValid_ && left_ == 0; }

  void bytes(const char *name, void *data, size_t size) {
    if (begin(name) != size) isValid_ = false;
    take(data, size);
  }

  void changes(const char *name, uint8_t *data, const uint8_t *original, size_t size) {
    std::vector<uint64_t> pages;
    vector(name, pages);
    if (!isValid_) return;
    std::memcpy(data, original, size);
    for (const uint64_t page : pages) {
      if (page >= size / kPageBytes) isValid_ = false;
      if (!isValid_) return;
      take(data + page * kPageBytes, kPageBytes);
    }
  }

  template <class Element>
  void vector(const char *name, std::vector<Element> &elements) {
    static_assert(std::is_trivially_copyable_v<Element> && !std::is_same_v<Element, bool>);
    const uint64_t count = begin(name);
    if (count > left_ / sizeof(Element)) isValid_ = false;
    if (!isValid_) return;
    elements.resize(count);
    take(elements.data(), count * sizeof(Element));
  }

 private:
  uint64_t begin(const char *name) {
    uint64_t header[2] = {};
    take(header, sizeof(header));
    if (header[0] != hash(name)) isValid_ = false;
    return header[1];
  }

  void take(void *data, size_t size) {
    if (size > left_) isValid_ = false;
    if (!isValid_ || size == 0) return;
    std::memcpy(data, next_, size);
    next_ += size;
    left_ -= size;
  }

  const uint8_t *next_;
  size_t left_;
  bool isValid_ = true;
};

template <class Archive, class Value>
void field(Archive &archive, const char *name, Value &value) {
  static_assert(std::is_trivially_copyable_v<Value> && !std::is_pointer_v<Value>);
  archive.bytes(name, &value, sizeof(value));
}

template <class Archive, class Element>
void field(Archive &archive, const char *name, std::vector<Element> &elements) {
  archive.vector(name, elements);
}

template <class Archive, class Element>
void field(Archive &archive, const char *name, std::vector<std::vector<Element>> &lists) {
  uint64_t count = lists.size();
  archive.bytes(name, &count, sizeof(count));
  if constexpr (Archive::isReading) lists.clear();
  for (uint64_t index = 0; index < count && archive.isValid(); index++) {
    if constexpr (Archive::isReading) lists.emplace_back();
    archive.vector(name, lists[index]);
  }
}

template <class Archive, class Element>
void field(Archive &archive, const char *name, std::deque<Element> &elements) {
  std::vector<Element> list(elements.begin(), elements.end());
  archive.vector(name, list);
  if constexpr (Archive::isReading) elements = std::deque<Element>(list.begin(), list.end());
}

template <class Archive, class Element>
void field(Archive &archive, const char *name, std::set<Element> &elements) {
  std::vector<Element> list(elements.begin(), elements.end());
  archive.vector(name, list);
  if constexpr (Archive::isReading) elements = std::set<Element>(list.begin(), list.end());
}

}  // namespace MachineState
