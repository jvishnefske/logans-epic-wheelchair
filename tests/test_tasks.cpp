// LightFlasher and SnorkelSwiveler (task.h) against the fake Arduino core.
#include <cstdlib>

#include "Arduino.h"
#include "check.h"
#include "task.h"

namespace {

constexpr int flasher_pin = 8;
constexpr int bubble_pin = 7;
constexpr int enable_pin = 1;
constexpr int step_pin = A4;
constexpr int dir_pin = A5;
constexpr int limit_pin = 9;

void test_task_clock(Checker &expect) {
    fake::reset();
    Task task;
    expect(task.state == TaskState::NOT_STARTED, "a new task has not started");
    fake::board().micros_now = 5'000'000;
    task.start();
    expect(task.state == TaskState::RUNNING && task.lastUpdate == 5000, "start() records the time and runs");
    delay(40);
    task.update();
    expect(task.lastUpdate == 5040, "update() moves the last update time on");
    task.stop();
    expect(task.state == TaskState::DONE, "stop() ends the task");
}

void test_flasher_hold(Checker &expect) {
    fake::reset();
    LightFlasher flasher(flasher_pin, false);
    flasher.start();
    expect(fake::board().pin_mode.at(flasher_pin) == OUTPUT, "the flasher pin is an output");
    expect(fake::board().pin_output.at(flasher_pin) == HIGH, "the light is on at start");
    flasher.update(10000);
    expect(flasher.state == TaskState::RUNNING && fake::board().pin_output.at(flasher_pin) == HIGH, "held for 10 s");
    flasher.update(1);
    expect(flasher.state == TaskState::DONE, "the hold ends after 10 s");
    expect(fake::board().pin_output.at(flasher_pin) == LOW, "the light is off once the hold ends");
}

void test_flasher_blink(Checker &expect) {
    fake::reset();
    LightFlasher flasher(flasher_pin, true);
    flasher.start();
    flasher.update(100);
    expect(fake::board().pin_output.at(flasher_pin) == HIGH, "on in the first half second");
    flasher.update(500);
    expect(fake::board().pin_output.at(flasher_pin) == LOW, "off in the second half second");
    flasher.update(2500);
    expect(fake::board().pin_output.at(flasher_pin) == HIGH, "the period wraps every second");
    flasher.update(60000);
    expect(flasher.state == TaskState::RUNNING, "a blinking flasher never stops by itself");
    flasher.stop();
    expect(flasher.state == TaskState::DONE && fake::board().pin_output.at(flasher_pin) == LOW, "stop() turns the light off");
}

SnorkelSwiveler make_snorkel() { return SnorkelSwiveler(bubble_pin, enable_pin, step_pin, dir_pin, limit_pin); }

void test_snorkel_idle(Checker &expect) {
    fake::reset();
    const SnorkelSwiveler snorkel = make_snorkel();
    expect(snorkel.state == TaskState::NOT_STARTED, "the snorkel waits to be started");
    expect(fake::board().pin_output.at(bubble_pin) == LOW, "the bubble motor is off at power-up");
    expect(fake::board().pin_output.at(enable_pin) == HIGH, "the stepper driver is disabled at power-up");
}

void test_snorkel_sweep(Checker &expect) {
    fake::reset();
    SnorkelSwiveler snorkel = make_snorkel();
    snorkel.start();
    expect(fake::board().pin_mode.at(limit_pin) == INPUT_PULLUP, "the limit switch has a pull-up");
    expect(fake::board().pin_output.at(bubble_pin) == HIGH, "bubbles while it swivels");
    expect(fake::board().pin_output.at(enable_pin) == LOW, "the stepper driver is enabled");

    snorkel.update(0);
    expect(fake::board().pin_output.at(dir_pin) == HIGH, "the first sweep steps one way");
    expect(fake::board().pin_writes.at(step_pin) == 2, "each step is one pulse");

    // Without the limit switch, each sweep ends after 150 steps; after four
    // sweeps (out, back, out, back) the snorkel stops.
    int updates = 1;
    while (snorkel.state == TaskState::RUNNING && updates < 1000) {
        snorkel.update(0);
        ++updates;
    }
    expect(snorkel.state == TaskState::DONE, "the snorkel stops after four sweeps");
    // 150 steps out; each turn then takes 10 steps, so the other sweeps
    // take 140 updates each, and the update after the fourth ends it.
    expect(updates == 150 + 3 * 140 + 1, "four sweeps of 150 steps");
    expect(fake::board().pin_output.at(bubble_pin) == LOW, "no bubbles once done");
    expect(fake::board().pin_output.at(enable_pin) == HIGH, "the stepper driver is disabled once done");
}

void test_snorkel_limit_switch(Checker &expect) {
    fake::reset();
    SnorkelSwiveler snorkel = make_snorkel();
    snorkel.start();
    snorkel.update(0);
    expect(fake::board().pin_output.at(dir_pin) == HIGH, "sweeps out first");
    fake::board().pin_input.at(limit_pin) = LOW; // the switch closes
    snorkel.update(0);
    expect(fake::board().pin_output.at(dir_pin) == LOW, "the limit switch turns the sweep back");
    snorkel.update(0);
    expect(fake::board().pin_output.at(dir_pin) == LOW, "a switch held closed turns it only once");
    fake::board().pin_input.at(limit_pin) = HIGH;
    snorkel.update(0);
    fake::board().pin_input.at(limit_pin) = LOW;
    snorkel.update(0);
    expect(fake::board().pin_output.at(dir_pin) == HIGH, "the next closing turns it again");
}

} // namespace

int main() {
    Checker expect;
    test_task_clock(expect);
    test_flasher_hold(expect);
    test_flasher_blink(expect);
    test_snorkel_idle(expect);
    test_snorkel_sweep(expect);
    test_snorkel_limit_switch(expect);
    if (expect.failures() != 0) {
        std::cerr << expect.failures() << " expectation(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "all task tests passed\n";
    return EXIT_SUCCESS;
}
