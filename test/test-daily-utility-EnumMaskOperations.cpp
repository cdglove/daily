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
#include <array>
#include <boost/test/unit_test.hpp>
#include <cstdint>
#include <numeric>

#include "daily/utility/EnumMaskOperations.hpp"

namespace test_enum_ops {

enum class Perm : std::uint8_t {
  None = 0,
  Read = 1 << 0,
  Write = 1 << 1,
  Exec = 1 << 2,
  All = Read | Write | Exec,
};
DAILY_ENABLE_ENUM_MASK(Perm)

enum class SignedFlag {
  None = 0,
  A = 1,
  B = 2,
  C = 4,
};
DAILY_ENABLE_ENUM_MASK(SignedFlag)

struct Record {
  enum class Flag : std::uint16_t {
    None = 0,
    InUse = 1,
    Directory = 2,
  };
  DAILY_ENABLE_CLASS_ENUM_MASK(Flag)
};

} // namespace test_enum_ops

namespace {

using test_enum_ops::Perm;
using test_enum_ops::Record;
using test_enum_ops::SignedFlag;

constexpr Perm make_rw() {
  Perm m = Perm::None;
  m |= Perm::Read;
  daily::set(m, Perm::Write, true);
  return m;
}

static_assert(daily::empty(Perm::None));
static_assert(!daily::any(Perm::None));
static_assert(!daily::empty(Perm::Read));
static_assert(daily::any(Perm::Read));
static_assert(daily::any(make_rw() & Perm::Read));
static_assert(daily::any(make_rw() & Perm::Write));
static_assert(daily::empty(make_rw() & Perm::Exec));
static_assert(daily::is_subset_of(make_rw(), Perm::All));
static_assert(!daily::is_subset_of(Perm::All, make_rw()));
static_assert((make_rw() - Perm::Write) == Perm::Read);
static_assert((Perm::Read | Perm::Write) == make_rw());
static_assert(daily::any((Record::Flag::InUse | Record::Flag::Directory) & Record::Flag::InUse));

} // namespace

BOOST_AUTO_TEST_SUITE(daily_utility_enum_mask_operations)

BOOST_AUTO_TEST_CASE(bitwise_and_set_operations) {
  Perm const rw = Perm::Read | Perm::Write;
  Perm const we = Perm::Write | Perm::Exec;

  BOOST_TEST(((rw & we) == Perm::Write));
  BOOST_TEST(((rw | we) == Perm::All));
  BOOST_TEST(((rw ^ we) == (Perm::Read | Perm::Exec)));
  BOOST_TEST(((rw - we) == Perm::Read));
  BOOST_TEST(((rw - Perm::Write) == Perm::Read));

  Perm const inv = ~Perm::Read;
  BOOST_TEST(daily::empty(inv & Perm::Read));
  BOOST_TEST(((inv & (Perm::Write | Perm::Exec)) == (Perm::Write | Perm::Exec)));

  Perm m = Perm::All;
  m &= rw;
  BOOST_TEST((m == rw));
  m ^= Perm::Write;
  BOOST_TEST((m == Perm::Read));
  m |= Perm::Exec;
  BOOST_TEST(((m == (Perm::Read | Perm::Exec))));
  m -= Perm::Read;
  BOOST_TEST((m == Perm::Exec));
}

BOOST_AUTO_TEST_CASE(helpers_and_bits_conversion) {
  Perm m = daily::from_bits<Perm>(0b101);
  BOOST_TEST(daily::to_bits(m) == 0b101u);
  BOOST_TEST(((m & (Perm::Read | Perm::Exec)) == (Perm::Read | Perm::Exec)));
  BOOST_TEST(daily::empty(m & Perm::Write));

  daily::set(m, Perm::Write, true);
  BOOST_TEST((m == Perm::All));
  daily::set(m, Perm::Write, false);
  BOOST_TEST(daily::empty(m & Perm::Write));
  daily::reset(m, Perm::Read | Perm::Exec);
  BOOST_TEST(daily::empty(m));
  BOOST_TEST(daily::is_subset_of(Perm::None, Perm::Read));
}

BOOST_AUTO_TEST_CASE(adl_works_inside_std_algorithms) {
  std::array<Perm, 3> const flags = {Perm::Read, Perm::Write, Perm::Exec};
  Perm const combined = std::accumulate(
      flags.begin(),
      flags.end(),
      Perm::None,
      [](Perm a, Perm b) { return a | b; });
  BOOST_TEST((combined == Perm::All));
}

BOOST_AUTO_TEST_CASE(class_nested_enum_and_signed_enum) {
  Record::Flag f = Record::Flag::InUse | Record::Flag::Directory;
  BOOST_TEST(daily::any(f & Record::Flag::InUse));
  BOOST_TEST(daily::any(f & Record::Flag::Directory));
  f -= Record::Flag::InUse;
  BOOST_TEST((f == Record::Flag::Directory));

  SignedFlag const ab = SignedFlag::A | SignedFlag::B;
  BOOST_TEST(daily::any(ab & SignedFlag::A));
  BOOST_TEST(daily::is_subset_of(ab, ab | SignedFlag::C));
  BOOST_TEST(daily::empty(~SignedFlag::A & SignedFlag::A));
}

BOOST_AUTO_TEST_SUITE_END()
