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
#include <boost/test/unit_test.hpp>
#include <cstdint>
#include <type_traits>

#include "daily/utility/EnumMask.hpp"

namespace {

enum class Perm : std::uint8_t {
  None = 0,
  Read = 1 << 0,
  Write = 1 << 1,
  Exec = 1 << 2,
  All = Read | Write | Exec,
};

enum class SignedFlag {
  None = 0,
  A = 1,
  B = 2,
  C = 4,
};

using PermMask = daily::EnumMask<Perm>;
using SignedMask = daily::EnumMask<SignedFlag>;

static_assert(std::is_trivially_copyable_v<PermMask>);
static_assert(std::is_standard_layout_v<PermMask>);
static_assert(sizeof(PermMask) == sizeof(Perm));
static_assert(std::is_same_v<PermMask::StorageType, std::uint8_t>);
static_assert(std::is_unsigned_v<SignedMask::StorageType>);
static_assert(sizeof(SignedMask) == sizeof(SignedFlag));

constexpr PermMask make_rw() {
  PermMask m;
  m |= Perm::Read;
  m.set(Perm::Write, true);
  return m;
}

static_assert(PermMask().empty());
static_assert(!PermMask());
static_assert(make_rw().contains(Perm::Read));
static_assert(make_rw().contains(Perm::Write));
static_assert(!make_rw().any(Perm::Exec));
static_assert(make_rw().is_subset_of(Perm::All));
static_assert(!PermMask(Perm::All).is_subset_of(make_rw()));
static_assert((make_rw() - Perm::Write) == Perm::Read);
static_assert((Perm::Read | PermMask(Perm::Write)) == make_rw());

} // namespace

BOOST_AUTO_TEST_SUITE(daily_utility_enum_mask)

BOOST_AUTO_TEST_CASE(default_and_enum_construction) {
  PermMask empty;
  BOOST_TEST(empty.empty());
  BOOST_TEST(!empty);
  BOOST_TEST(empty.value() == 0u);
  BOOST_TEST((empty == Perm::None));

  PermMask r = Perm::Read;
  BOOST_TEST(!r.empty());
  BOOST_TEST(static_cast<bool>(r));
  BOOST_TEST(r.value() == 1u);
  BOOST_TEST((r == Perm::Read));
  BOOST_TEST((Perm::Read == r));
  BOOST_TEST((r != Perm::Write));
}

BOOST_AUTO_TEST_CASE(from_bits_and_clear) {
  PermMask m = PermMask::from_bits(0b101);
  BOOST_TEST(m.contains(Perm::Read));
  BOOST_TEST(!m.contains(Perm::Write));
  BOOST_TEST(m.contains(Perm::Exec));
  m.clear();
  BOOST_TEST(m.empty());
}

BOOST_AUTO_TEST_CASE(bitwise_and_set_operations) {
  PermMask rw = PermMask(Perm::Read) | Perm::Write;
  PermMask we = Perm::Write | PermMask(Perm::Exec);

  BOOST_TEST(((rw & we) == Perm::Write));
  BOOST_TEST(((rw | we) == Perm::All));
  BOOST_TEST(((rw ^ we) == (PermMask(Perm::Read) | Perm::Exec)));
  BOOST_TEST(((rw - we) == Perm::Read));
  BOOST_TEST(((rw - Perm::Write) == Perm::Read));

  PermMask inv = ~PermMask(Perm::Read);
  BOOST_TEST(!inv.any(Perm::Read));
  BOOST_TEST(inv.contains(Perm::Write));
  BOOST_TEST(inv.contains(Perm::Exec));

  PermMask m = Perm::All;
  m &= rw;
  BOOST_TEST((m == rw));
  m ^= Perm::Write;
  BOOST_TEST((m == Perm::Read));
  m |= Perm::Exec;
  BOOST_TEST(((m == (PermMask(Perm::Read) | Perm::Exec))));
  m -= Perm::Read;
  BOOST_TEST((m == Perm::Exec));
}

BOOST_AUTO_TEST_CASE(set_reset_and_predicates) {
  PermMask m;
  m.set(Perm::Read);
  m.set(Perm::Write, true);
  BOOST_TEST(m.contains(PermMask(Perm::Read) | Perm::Write));
  BOOST_TEST(!m.contains(Perm::All));
  BOOST_TEST(m.any(PermMask(Perm::Write) | Perm::Exec));
  BOOST_TEST(!m.any(Perm::Exec));
  BOOST_TEST(m.is_subset_of(Perm::All));
  BOOST_TEST(PermMask().is_subset_of(m));
  BOOST_TEST(!PermMask(Perm::All).is_subset_of(m));

  m.set(Perm::Write, false);
  BOOST_TEST((m == Perm::Read));
  m.reset(Perm::Read);
  BOOST_TEST(m.empty());
}

BOOST_AUTO_TEST_CASE(signed_underlying_enum) {
  SignedMask ab = SignedMask(SignedFlag::A) | SignedFlag::B;
  BOOST_TEST(ab.contains(SignedFlag::A));
  BOOST_TEST(ab.is_subset_of(ab | SignedFlag::C));
  BOOST_TEST((~SignedMask(SignedFlag::A) & SignedFlag::A).empty());
}

BOOST_AUTO_TEST_SUITE_END()
