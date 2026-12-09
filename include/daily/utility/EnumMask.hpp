// Copyright (c) 2026 Christopher Glover.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
#ifndef DAILY_UTILITY_ENUMMASK_HPP
#define DAILY_UTILITY_ENUMMASK_HPP
#pragma once

#include <type_traits>

namespace daily {

// Type-safe bitmask wrapper around a bitflag enum. Standard-layout and
// trivially copyable, with the same size as the underlying enum.
template <typename Enum>
class EnumMask {
 public:
  static_assert(std::is_enum_v<Enum>, "Enum must be an enum type");
  using StorageType = std::make_unsigned_t<std::underlying_type_t<Enum>>;

  constexpr EnumMask() noexcept = default;

  // Converts implicitly so functions taking EnumMask<Enum> accept Enum values
  // directly.
  // NOLINTNEXTLINE(misc-explicit-constructor)
  constexpr EnumMask(Enum e) noexcept
      : bits_(as_bits(e)) {
  }

  constexpr EnumMask(EnumMask const&) noexcept = default;
  constexpr EnumMask(EnumMask&&) noexcept = default;
  constexpr EnumMask& operator=(EnumMask const&) noexcept = default;
  constexpr EnumMask& operator=(EnumMask&&) noexcept = default;
  ~EnumMask() = default;

  static constexpr EnumMask from_bits(StorageType bits) noexcept {
    return EnumMask(bits, 0);
  }

  constexpr EnumMask& operator&=(EnumMask e) noexcept {
    bits_ = static_cast<StorageType>(bits_ & e.bits_);
    return *this;
  }

  constexpr EnumMask& operator|=(EnumMask e) noexcept {
    bits_ = static_cast<StorageType>(bits_ | e.bits_);
    return *this;
  }

  constexpr EnumMask& operator^=(EnumMask e) noexcept {
    bits_ = static_cast<StorageType>(bits_ ^ e.bits_);
    return *this;
  }

  // Removes every bit set in e.
  constexpr EnumMask& operator-=(EnumMask e) noexcept {
    bits_ = static_cast<StorageType>(bits_ & ~e.bits_);
    return *this;
  }

  // Adds or removes every bit set in flags.
  constexpr EnumMask& set(EnumMask flags, bool on = true) noexcept {
    return on ? (*this |= flags) : (*this -= flags);
  }

  // Removes every bit set in flags.
  constexpr EnumMask& reset(EnumMask flags) noexcept {
    return *this -= flags;
  }

  constexpr StorageType value() const noexcept {
    return bits_;
  }

  constexpr bool empty() const noexcept {
    return bits_ == 0;
  }

  // Whether any bit set in flags is also set in this mask.
  constexpr bool any(EnumMask flags) const noexcept {
    return (bits_ & flags.bits_) != 0;
  }

  // Whether every bit set in flags is also set in this mask.
  constexpr bool contains(EnumMask flags) const noexcept {
    return (bits_ & flags.bits_) == flags.bits_;
  }

  // Whether every bit set in this mask is also set in other.
  constexpr bool is_subset_of(EnumMask other) const noexcept {
    return (bits_ & ~other.bits_) == 0;
  }

  constexpr void clear() noexcept {
    bits_ = 0;
  }

  constexpr explicit operator bool() const noexcept {
    return bits_ != 0;
  }

  friend constexpr EnumMask operator~(EnumMask a) noexcept {
    return EnumMask(static_cast<StorageType>(~a.bits_), 0);
  }

  friend constexpr EnumMask operator&(EnumMask a, EnumMask b) noexcept {
    return EnumMask(static_cast<StorageType>(a.bits_ & b.bits_), 0);
  }

  friend constexpr EnumMask operator|(EnumMask a, EnumMask b) noexcept {
    return EnumMask(static_cast<StorageType>(a.bits_ | b.bits_), 0);
  }

  friend constexpr EnumMask operator^(EnumMask a, EnumMask b) noexcept {
    return EnumMask(static_cast<StorageType>(a.bits_ ^ b.bits_), 0);
  }

  friend constexpr EnumMask operator-(EnumMask a, EnumMask b) noexcept {
    return EnumMask(static_cast<StorageType>(a.bits_ & ~b.bits_), 0);
  }

  friend constexpr bool operator==(EnumMask a, EnumMask b) noexcept = default;

 private:
  constexpr EnumMask(StorageType bits, int) noexcept
      : bits_(bits) {
  }

  static constexpr StorageType as_bits(Enum e) noexcept {
    return static_cast<StorageType>(e);
  }

  StorageType bits_ = 0;
};

} // namespace daily

#endif // DAILY_UTILITY_ENUMMASK_HPP
