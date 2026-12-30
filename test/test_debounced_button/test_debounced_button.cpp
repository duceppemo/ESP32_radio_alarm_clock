#include <unity.h>

#include "DebouncedButton.h"

namespace {
constexpr uint8_t kPin = 5;  // active-low: HIGH at rest, LOW when pressed

void advance(uint32_t deltaMs) { native_fake_millis_value() += deltaMs; }
}  // namespace

void setUp() {
  native_fake_millis_value() = 1000;
  native_fake_digital_state(kPin) = HIGH;
}
void tearDown() {}

void test_a_press_counts_once_it_has_been_held_for_the_debounce_time() {
  DebouncedButton button(kPin);
  button.update();
  TEST_ASSERT_FALSE(button.isDown());

  native_fake_digital_state(kPin) = LOW;
  button.update();  // first sight of the new level -- not trusted yet
  TEST_ASSERT_FALSE(button.justPressed());
  TEST_ASSERT_FALSE(button.isDown());

  advance(29);
  button.update();
  TEST_ASSERT_FALSE(button.isDown());

  advance(1);
  button.update();
  TEST_ASSERT_TRUE(button.justPressed());
  TEST_ASSERT_TRUE(button.isDown());

  advance(10);
  button.update();
  TEST_ASSERT_FALSE(button.justPressed());  // an edge, reported exactly once
  TEST_ASSERT_TRUE(button.isDown());
}

void test_a_single_stray_sample_is_not_a_press() {
  // Regression: the first differing sample was committed immediately and
  // only *further* changes were locked out for 30ms -- so one noisy read on
  // a long panel-button wire became a complete press and release (a snooze,
  // a volume step, a menu tap nobody made).
  DebouncedButton button(kPin);
  button.update();

  native_fake_digital_state(kPin) = LOW;  // glitch
  advance(1);
  button.update();
  native_fake_digital_state(kPin) = HIGH;  // gone by the next pass
  advance(1);
  button.update();
  TEST_ASSERT_FALSE(button.justPressed());

  for (int i = 0; i < 100; i++) {
    advance(1);
    button.update();
    TEST_ASSERT_FALSE(button.justPressed());
    TEST_ASSERT_FALSE(button.justReleased());
  }
  TEST_ASSERT_FALSE(button.isDown());
}

void test_contact_bounce_produces_one_press_and_one_release() {
  DebouncedButton button(kPin);
  button.update();
  int presses = 0;
  int releases = 0;
  auto poll = [&](uint8_t level, uint32_t forMs) {
    native_fake_digital_state(kPin) = level;
    for (uint32_t i = 0; i < forMs; i++) {
      advance(1);
      button.update();
      if (button.justPressed()) presses++;
      if (button.justReleased()) releases++;
    }
  };

  for (int i = 0; i < 5; i++) {  // 20ms of chatter going down
    poll(LOW, 2);
    poll(HIGH, 2);
  }
  poll(LOW, 200);                // then solidly down
  for (int i = 0; i < 5; i++) {  // and chatter coming back up
    poll(HIGH, 2);
    poll(LOW, 2);
  }
  poll(HIGH, 200);

  TEST_ASSERT_EQUAL(1, presses);
  TEST_ASSERT_EQUAL(1, releases);
}

void test_an_active_high_button_reads_the_other_way_up() {
  native_fake_digital_state(kPin) = LOW;  // this one rests LOW
  DebouncedButton button(kPin, /*activeHigh=*/true);
  button.update();
  advance(50);
  button.update();
  TEST_ASSERT_FALSE(button.isDown());

  native_fake_digital_state(kPin) = HIGH;
  button.update();
  advance(50);
  button.update();
  TEST_ASSERT_TRUE(button.justPressed());
}

// Holds the button for `ms`, polling every millisecond, and counts how many
// times triggered() fired (the press itself included).
int triggersWhileHeld(DebouncedButton &button, uint32_t ms) {
  int fired = 0;
  native_fake_digital_state(kPin) = LOW;
  for (uint32_t i = 0; i < ms; i++) {
    advance(1);
    button.update();
    if (button.triggered()) fired++;
  }
  return fired;
}

void test_holding_repeats_after_a_delay_then_at_a_steady_rate() {
  DebouncedButton button(kPin);
  button.update();

  // The press lands 30ms in. Repeats follow at +450ms, then every 150ms:
  // 30, 480, 630, 780, 930 -> five by the one-second mark.
  TEST_ASSERT_EQUAL(1, triggersWhileHeld(button, 400));
  TEST_ASSERT_EQUAL(4, triggersWhileHeld(button, 600));
}

void test_repeat_timing_survives_the_millis_rollover() {
  // Regression: the next repeat was a precomputed deadline (millis() +
  // delay). Computed just before millis() wraps (every ~49.7 days), that
  // deadline is a small number, and "millis() >= deadline" is then true on
  // every single pass -- one held volume button ran straight to the end stop.
  native_fake_millis_value() = 0xFFFFFFFFu - 200;  // 200ms before the wrap
  DebouncedButton button(kPin);
  button.update();

  // Same schedule as above, with the wrap falling inside the initial delay.
  TEST_ASSERT_EQUAL(1, triggersWhileHeld(button, 400));
  TEST_ASSERT_EQUAL(4, triggersWhileHeld(button, 600));
}

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;
  UNITY_BEGIN();
  RUN_TEST(test_a_press_counts_once_it_has_been_held_for_the_debounce_time);
  RUN_TEST(test_a_single_stray_sample_is_not_a_press);
  RUN_TEST(test_contact_bounce_produces_one_press_and_one_release);
  RUN_TEST(test_an_active_high_button_reads_the_other_way_up);
  RUN_TEST(test_holding_repeats_after_a_delay_then_at_a_steady_rate);
  RUN_TEST(test_repeat_timing_survives_the_millis_rollover);
  return UNITY_END();
}
