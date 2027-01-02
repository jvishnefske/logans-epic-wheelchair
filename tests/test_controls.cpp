// The controls sketch (controls.ino with audio.h and task.h) run against
// the fake Arduino core and Wave Shield: buttons, lights, sounds and the
// snorkel, as setup() and loop() drive them.
#include <array>
#include <chrono>
#include <cstdlib>
#include <string>
#include <string_view>
#include <thread>

#include "Arduino.h"
#include "WaveHC.h"
#include "check.h"

#include "controls.ino"

namespace {

using enum TaskState;

void press(int pin) {
    fake::board().pin_input.at(pin) = LOW;
    loop();
}

void release(int pin) {
    fake::board().pin_input.at(pin) = HIGH;
    loop();
}

void click(int pin) {
    press(pin);
    release(pin);
}

bool contains(std::string_view text, const char *part) { return text.contains(part); }

void test_setup(Checker &expect) {
    fake::reset();
    fake::reset_audio();
    fake::shield().card_files = {"T-OR-T.WAV", "FIRE-01.WAV", "BARK-01.WAV", "TIRE-01.WAV"};
    setup();
    expect(fake::board().pin_mode.at(HEADLIGHT_INPUT) == INPUT_PULLUP, "buttons have pull-ups");
    expect(fake::board().pin_mode.at(SNORKEL_INPUT) == INPUT_PULLUP, "the snorkel button has a pull-up");
    expect(fake::board().pin_mode.at(HEADLIGHTS_OUTPUT) == OUTPUT, "the headlights are an output");
    expect(fake::board().pin_mode.at(FLASHERS_OUTPUT) == OUTPUT, "the flashers are an output");
    expect(contains(fake::board().serial, "Files found:") && contains(fake::board().serial, "TIRE-01.WAV"),
           "setup lists the card");
    expect(fake::shield().played == std::vector<std::string>{"T-OR-T.WAV"}, "setup greets with trick or treat");
}

void test_headlights(Checker &expect) {
    // All buttons read released on the first loop, so each one's release
    // action runs once: the headlights go off.
    loop();
    expect(fake::board().pin_output.at(HEADLIGHTS_OUTPUT) == LOW, "headlights start off");
    press(HEADLIGHT_INPUT);
    expect(fake::board().pin_output.at(HEADLIGHTS_OUTPUT) == HEADLIGHT_BRIGHTNESS, "the switch turns the headlights on");
    loop();
    expect(fake::board().pin_output.at(HEADLIGHTS_OUTPUT) == HEADLIGHT_BRIGHTNESS, "they stay on while it is held");
    release(HEADLIGHT_INPUT);
    expect(fake::board().pin_output.at(HEADLIGHTS_OUTPUT) == LOW, "releasing it turns them off");
}

void test_trick_or_treat(Checker &expect) {
    fake::shield().played.clear();
    click(TRICK_OR_TREAT_INPUT);
    expect(fake::shield().played == std::vector<std::string>{"T-OR-T.WAV"}, "the button says trick or treat");
    expect(fake::shield().stops == 1, "the greeting still playing is stopped first");
}

void test_sound_cycle(Checker &expect) {
    fake::shield().played.clear();
    click(SOUND_BYTE_INPUT);
    expect(fake::shield().played.back() == "FIRE-01.WAV", "the first sound is the siren");
    expect(flasher.state == RUNNING && fake::board().pin_output.at(FLASHERS_OUTPUT) == HIGH, "the siren lights the flashers");
    click(SOUND_BYTE_INPUT);
    expect(fake::shield().played.back() == "BARK-01.WAV", "then the bark");
    expect(flasher.state == DONE && fake::board().pin_output.at(FLASHERS_OUTPUT) == LOW, "the bark stops the flashers");
    click(SOUND_BYTE_INPUT);
    expect(fake::shield().played.back() == "TIRE-01.WAV", "then the tyre squeal");
    click(SOUND_BYTE_INPUT);
    expect(fake::shield().played.back() == "FIRE-01.WAV", "then round to the siren again");
    expect(fake::shield().played.size() == 4, "one sound per press");
}

void test_flasher_times_out(Checker &expect) {
    // loop() updates running tasks; the siren's flashers go out after 10 s.
    for (int i = 0; i < 50 && flasher.state == RUNNING; ++i) {
        delay(500);
        loop();
    }
    expect(flasher.state == DONE && fake::board().pin_output.at(FLASHERS_OUTPUT) == LOW, "the flashers time out");
}

void test_snorkel_button(Checker &expect) {
    press(SNORKEL_INPUT);
    expect(snorkel.state == RUNNING, "the button starts the snorkel");
    release(SNORKEL_INPUT);
    for (int i = 0; i < 1000 && snorkel.state == RUNNING; ++i) {
        loop();
    }
    expect(snorkel.state == DONE, "loop() runs the snorkel to the end of its sweeps");
    press(SNORKEL_INPUT);
    expect(snorkel.state == RUNNING, "it can be started again");
    press(SNORKEL_INPUT);
    expect(snorkel.state == RUNNING, "pressing while it runs does not restart it");
}

void test_audio_errors(Checker &expect) {
    Audio audio_under_test;
    fake::board().serial.clear();
    fake::shield().played.clear();
    std::string missing = "MISSING.WAV";
    audio_under_test.play(missing.data());
    expect(contains(fake::board().serial, "Couldn't open file MISSING.WAV"), "a missing file is reported");
    fake::shield().not_wav = {"BARK-01.WAV"};
    std::string bark = "BARK-01.WAV";
    audio_under_test.play(bark.data());
    expect(contains(fake::board().serial, "Not a valid WAV"), "a file that is not a WAV is reported");
    expect(fake::shield().played.empty(), "neither is played");
    fake::shield().not_wav.clear();
}

void test_audio_toggle(Checker &expect) {
    Audio player;
    fake::shield().played.clear();
    std::string tire = "TIRE-01.WAV";
    std::string bark = "BARK-01.WAV";
    expect(player.toggle(tire.data()), "toggle plays a sound when nothing has played yet");
    expect(!player.toggle(tire.data()), "toggling the playing sound stops it");
    expect(!player.isPlaying(), "and nothing plays then");
    expect(player.toggle(tire.data()), "toggling it again plays it again");
    expect(player.toggle(bark.data()), "toggling another sound switches to it");
    expect(fake::shield().played == std::vector<std::string>{"TIRE-01.WAV", "TIRE-01.WAV", "BARK-01.WAV"}, "toggle order");
    player.stop();
    expect(!player.isPlaying(), "stop() stops the sound");
}


/**
 * Runs setup() on a card that fails to initialise, reporting error code and
 * data. The sketch then halts in a busy loop, as on the board, so setup()
 * runs on a thread left spinning until the test program ends, and the
 * report is read once it has had time to be printed.
 */
std::string failed_setup_report(std::uint8_t code, std::uint8_t data) {
    fake::reset();
    fake::reset_audio();
    fake::shield().card_fails = true;
    fake::shield().card_error_code = code;
    fake::shield().card_error_data = data;
    // One Audio per call, each left to its thread, for as long as the program runs.
    static std::array<Audio, 2> halted;
    static std::size_t next = 0;
    std::thread([audio = &halted.at(next++)] { audio->setup(); }).detach();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    return fake::board().serial;
}

void test_card_errors(Checker &expect) {
    const std::string io_error = failed_setup_report(5, 7);
    expect(contains(io_error, "Error: Card init. failed!"), "a card that does not initialise is reported");
    expect(contains(io_error, "SD I/O error: 5, 7"), "with the card's error code and data");
    const std::string no_code = failed_setup_report(0, 0);
    expect(contains(no_code, "Error: Card init. failed!") && !contains(no_code, "SD I/O error"),
           "a failure with no error code reports no I/O error");
}

} // namespace

int main() {
    Checker expect;
    test_setup(expect);
    test_headlights(expect);
    test_trick_or_treat(expect);
    test_sound_cycle(expect);
    test_flasher_times_out(expect);
    test_snorkel_button(expect);
    test_audio_errors(expect);
    test_audio_toggle(expect);
    test_card_errors(expect);
    if (expect.failures() != 0) {
        std::cerr << expect.failures() << " expectation(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "all controls tests passed\n";
    return EXIT_SUCCESS;
}
