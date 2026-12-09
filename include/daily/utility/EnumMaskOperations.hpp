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
#ifndef DAILY_UTILITY_ENUMMASKOPERATIONS_HPP
#define DAILY_UTILITY_ENUMMASKOPERATIONS_HPP
#pragma once

#include <type_traits>

namespace daily {

// Opt-in trait for bitmask enums. Prefer DAILY_ENABLE_ENUM_MASK(Enum) in the
// enum's namespace (or DAILY_ENABLE_CLASS_ENUM_MASK(Enum) inside a class),
// which defines ADL-discoverable operators and hooks into this concept
// automatically.
template <typename Enum>
inline constexpr bool enable_enum_mask_v = false;

template <typename Enum>
concept EnumMaskType =
    std::is_enum_v<Enum> &&
    (enable_enum_mask_v<Enum> || requires(Enum e) { daily_enable_enum_mask(e); });

namespace detail {

template <typename Enum>
using enum_mask_storage_t = std::make_unsigned_t<std::underlying_type_t<Enum>>;

} // namespace detail

template <EnumMaskType Enum>
constexpr detail::enum_mask_storage_t<Enum> to_bits(Enum e) noexcept {
  return static_cast<detail::enum_mask_storage_t<Enum>>(e);
}

template <EnumMaskType Enum>
constexpr Enum from_bits(detail::enum_mask_storage_t<Enum> bits) noexcept {
  return static_cast<Enum>(bits);
}

// Whether no bits are set.
template <EnumMaskType Enum>
constexpr bool empty(Enum a) noexcept {
  return to_bits(a) == 0;
}

// Whether any bit is set.
template <EnumMaskType Enum>
constexpr bool any(Enum a) noexcept {
  return to_bits(a) != 0;
}

// Whether every bit set in a is also set in other.
template <EnumMaskType Enum>
constexpr bool is_subset_of(Enum a, Enum other) noexcept {
  return (to_bits(a) & ~to_bits(other)) == 0;
}

// Adds or removes every bit set in flags in place.
template <EnumMaskType Enum>
constexpr Enum& set(Enum& a, Enum flags, bool on = true) noexcept {
  using S = detail::enum_mask_storage_t<Enum>;
  a = from_bits<Enum>(
      on ? static_cast<S>(to_bits(a) | to_bits(flags))
         : static_cast<S>(to_bits(a) & ~to_bits(flags)));
  return a;
}

// Removes every bit set in flags in place.
template <EnumMaskType Enum>
constexpr Enum& reset(Enum& a, Enum flags) noexcept {
  return set(a, flags, false);
}

} // namespace daily

#define DAILY_DETAIL_ENUM_MASK_OPS(PREFIX, Enum)                             \
  PREFIX constexpr void daily_enable_enum_mask(Enum) noexcept {}             \
  PREFIX constexpr Enum operator~(Enum a) noexcept {                         \
    using S = ::daily::detail::enum_mask_storage_t<Enum>;                    \
    return ::daily::from_bits<Enum>(static_cast<S>(~::daily::to_bits(a)));   \
  }                                                                          \
  PREFIX constexpr Enum operator|(Enum a, Enum b) noexcept {                 \
    using S = ::daily::detail::enum_mask_storage_t<Enum>;                    \
    return ::daily::from_bits<Enum>(                                         \
        static_cast<S>(::daily::to_bits(a) | ::daily::to_bits(b)));          \
  }                                                                          \
  PREFIX constexpr Enum operator&(Enum a, Enum b) noexcept {                 \
    using S = ::daily::detail::enum_mask_storage_t<Enum>;                    \
    return ::daily::from_bits<Enum>(                                         \
        static_cast<S>(::daily::to_bits(a) & ::daily::to_bits(b)));          \
  }                                                                          \
  PREFIX constexpr Enum operator^(Enum a, Enum b) noexcept {                 \
    using S = ::daily::detail::enum_mask_storage_t<Enum>;                    \
    return ::daily::from_bits<Enum>(                                         \
        static_cast<S>(::daily::to_bits(a) ^ ::daily::to_bits(b)));          \
  }                                                                          \
  PREFIX constexpr Enum operator-(Enum a, Enum b) noexcept {                 \
    using S = ::daily::detail::enum_mask_storage_t<Enum>;                    \
    return ::daily::from_bits<Enum>(                                         \
        static_cast<S>(::daily::to_bits(a) & ~::daily::to_bits(b)));         \
  }                                                                          \
  PREFIX constexpr Enum& operator|=(Enum& a, Enum b) noexcept {              \
    return a = a | b;                                                        \
  }                                                                          \
  PREFIX constexpr Enum& operator&=(Enum& a, Enum b) noexcept {              \
    return a = a & b;                                                        \
  }                                                                          \
  PREFIX constexpr Enum& operator^=(Enum& a, Enum b) noexcept {              \
    return a = a ^ b;                                                        \
  }                                                                          \
  PREFIX constexpr Enum& operator-=(Enum& a, Enum b) noexcept {              \
    return a = a - b;                                                        \
  }

// Enables ADL-discoverable bitmask operators and daily:: helpers for a
// namespace-scope enum. Invoke in the same namespace as Enum.
#define DAILY_ENABLE_ENUM_MASK(Enum) DAILY_DETAIL_ENUM_MASK_OPS(inline, Enum)

// Enables ADL-discoverable bitmask operators and daily:: helpers for an enum
// nested inside a class or struct. Invoke inside the enclosing class body.
#define DAILY_ENABLE_CLASS_ENUM_MASK(Enum) DAILY_DETAIL_ENUM_MASK_OPS(friend, Enum)

#endif // DAILY_UTILITY_ENUMMASKOPERATIONS_HPP
