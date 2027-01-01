// =============================================================================
// EH3D-NODE-HMI-GUI - tests/test_screen_net.cpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-HMI-GUI - host tests of the network rules of the screen: the choice of the link, the accepted names and passwords, the console command, the waits and the texts.
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "../core/font_ranges.hpp"
#include "../core/screen_net.hpp"
#include "../core/screen_net_text.hpp"

static int failures = 0;
static int checks = 0;
#define CHECK(condition)                                                \
  do {                                                                  \
    ++checks;                                                           \
    if (!(condition)) {                                                 \
      ++failures;                                                       \
      std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #condition);  \
    }                                                                   \
  } while (0)

using namespace hmi;
using namespace hmi::net;

static void the_cable_wins_and_wifi_needs_a_stored_network() {
  for (const bool eth : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const bool cable : {false, true}) {
        for (const bool stored : {false, true}) {
          const Link l = choose_link({eth, radio}, cable, stored);
          if (eth && cable) CHECK(l == Link::Ethernet);
          else if (radio && stored) CHECK(l == Link::Wifi);
          else CHECK(l == Link::None);
        }
      }
    }
  }
}

static void names_and_passwords_have_their_limits() {
  CHECK(check_credentials("taller", "12345678") == Credentials::Ok);
  // a good network that could not be written is said as such, not as saved nor as a bad password
  CHECK(problem_of(Credentials::NotStored) == N::NotStored && problem_of(Credentials::BadName) == N::BadName && problem_of(Credentials::BadPassword) == N::BadPassword);
  CHECK(check_credentials("open network", "") == Credentials::Ok);
  CHECK(check_credentials(std::string(32, 'a'), std::string(63, 'p')) == Credentials::Ok);
  CHECK(check_credentials("a", std::string(64, 'F')) == Credentials::Ok);
  CHECK(check_credentials("", "12345678") == Credentials::BadName);
  CHECK(check_credentials(std::string(33, 'a'), "12345678") == Credentials::BadName);
  CHECK(check_credentials("a\nb", "12345678") == Credentials::BadName);
  CHECK(check_credentials(std::string("a\0b", 3), "12345678") == Credentials::BadName);
  CHECK(check_credentials("a\x7F", "12345678") == Credentials::BadName);
  CHECK(check_credentials("a", "1234567") == Credentials::BadPassword);
  CHECK(check_credentials("a", std::string(65, 'p')) == Credentials::BadPassword);
  CHECK(check_credentials("a", std::string(64, 'g')) == Credentials::BadPassword);
  CHECK(check_credentials("a", "1234\t678") == Credentials::BadPassword);
  CHECK(check_credentials("a", "1234567\xC3\xB1") == Credentials::BadPassword);
}

static void the_console_command_is_read_strictly() {
  CHECK(parse_command({}).verb == Verb::Help);
  CHECK(parse_command({"status"}).verb == Verb::Status);
  CHECK(parse_command({"forget"}).verb == Verb::Forget);
  CHECK(parse_command({"forget", "now"}).verb == Verb::Help);
  CHECK(parse_command({"set"}).verb == Verb::Help);
  CHECK(parse_command({"set", "a", "b", "c"}).verb == Verb::Help);
  CHECK(parse_command({"erase"}).verb == Verb::Help);
  const Command open = parse_command({"set", "my shop"});
  CHECK(open.verb == Verb::Set && open.name == "my shop" && open.password.empty());
  const Command closed = parse_command({"set", "shop", "secret password"});
  CHECK(closed.verb == Verb::Set && closed.name == "shop" && closed.password == "secret password");
}

static void the_waits_grow_and_stop_at_half_a_minute() {
  std::uint32_t last = 0;
  for (unsigned n = 0; n < 100; ++n) {
    const std::uint32_t wait = retry_wait_ms(n);
    CHECK(wait >= last && wait >= 1000 && wait <= 30000);
    last = wait;
  }
  CHECK(retry_wait_ms(1) == 1000 && retry_wait_ms(3) == 4000 && retry_wait_ms(5) == 16000 && retry_wait_ms(6) == 30000);
}

static bool in_font(unsigned cp) {
  for (const CodeRange& r : kFontRanges)
    if (cp >= r.lo && cp <= r.hi) return true;
  return false;
}

static void every_text_exists_in_every_language_and_can_be_drawn() {
  for (std::size_t n = 0; n < static_cast<std::size_t>(N::Count); ++n) {
    for (const char* text : net_row(static_cast<N>(n))) {
      const std::string s = text;
      CHECK(!s.empty());
      std::size_t i = 0;
      while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        unsigned cp = more == 0 ? c : c & (0x3F >> more);
        for (int k = 1; k <= more; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0x3F);
        i += static_cast<std::size_t>(more) + 1;
        CHECK(in_font(cp));
      }
    }
  }
}

static void the_line_of_the_card_never_shows_more_than_the_name_and_the_address() {
  CHECK(status_line(Status::NoRadio, "shop", "1.2.3.4", Lang::En) == "This firmware has no network.");
  CHECK(status_line(Status::NotSet, "shop", "", Lang::En) == "No network set.");
  CHECK(status_line(Status::Joined, "shop", "192.168.0.7", Lang::En) == "Wi-Fi  Connected: shop  192.168.0.7");
  CHECK(status_line(Status::Joining, "shop", "192.168.0.7", Lang::En) == "Wi-Fi  Connecting: shop");
  CHECK(status_line(Status::Failed, "shop", "", Lang::Es) == "Wi-Fi  Sin conexión: shop");
}

static void a_join_that_fails_or_stays_half_way_is_tried_again() {
  // a join that failed before the radio left Off, and one that failed: again after the wait
  for (const Phase p : {Phase::Off, Phase::Failed}) {
    JoinWatch w;
    CHECK(!w.again(p, 500));
    CHECK(w.again(p, 500));
    CHECK(!w.again(p, 500));  // the next wait is longer
  }
  // associated and never given an address
  JoinWatch half;
  for (std::uint32_t t = 500; t < kJoinLimitMs; t += 500) CHECK(!half.again(Phase::Joining, 500));
  CHECK(half.again(Phase::Joining, 500));
  JoinWatch good;
  CHECK(!good.again(Phase::Joined, 600000));
}

static void a_new_image_is_confirmed_only_when_the_screen_works() {
  CHECK(image_may_be_confirmed(true, true, false, false));
  CHECK(image_may_be_confirmed(true, true, true, true));
  CHECK(!image_may_be_confirmed(true, true, true, false));  // a stored network that never connects
  CHECK(!image_may_be_confirmed(false, true, false, false));
  CHECK(!image_may_be_confirmed(true, false, false, false));
}

int main() {
    a_new_image_is_confirmed_only_when_the_screen_works();
    a_join_that_fails_or_stays_half_way_is_tried_again();
  the_cable_wins_and_wifi_needs_a_stored_network();
  names_and_passwords_have_their_limits();
  the_console_command_is_read_strictly();
  the_waits_grow_and_stop_at_half_a_minute();
  every_text_exists_in_every_language_and_can_be_drawn();
  the_line_of_the_card_never_shows_more_than_the_name_and_the_address();
  std::printf("%d checks, %d failures\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
