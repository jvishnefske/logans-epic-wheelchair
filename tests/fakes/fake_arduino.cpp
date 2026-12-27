#include <algorithm>
#include <string>

#include "Arduino.h"
#include "WaveHC.h"
#include "WaveUtil.h"

namespace fake {

Board &board() {
    static Board the_board;
    return the_board;
}

Shield &shield() {
    static Shield the_shield;
    return the_shield;
}

void reset() {
    Board &b = board();
    b.pin_mode.fill(-1);
    b.pin_output.fill(LOW);
    // Every input idles high: the buttons use INPUT_PULLUP.
    b.pin_input.fill(HIGH);
    b.pin_writes.fill(0);
    b.micros_now = 0;
    b.serial.clear();
}

void reset_audio() { shield() = Shield{}; }

} // namespace fake

const FakeSerial Serial;

unsigned long millis() { return fake::board().micros_now / 1000; }
void delay(unsigned long ms) { fake::board().micros_now += ms * 1000; }
void delayMicroseconds(unsigned int us) { fake::board().micros_now += us; }
void pinMode(int pin, int mode) { fake::board().pin_mode.at(pin) = mode; }
void digitalWrite(int pin, int value) {
    fake::board().pin_output.at(pin) = value == LOW ? LOW : HIGH;
    ++fake::board().pin_writes.at(pin);
}
int digitalRead(int pin) { return fake::board().pin_input.at(pin); }
void analogWrite(int pin, int value) {
    fake::board().pin_output.at(pin) = value;
    ++fake::board().pin_writes.at(pin);
}

void FakeSerial::begin(long) const {
    // The fake port needs no set-up.
}
void FakeSerial::print(const char *text) const { fake::board().serial += text; }
void FakeSerial::print(unsigned value, int) const { fake::board().serial += std::to_string(value); }
void FakeSerial::println(const char *text) const { fake::board().serial += std::string(text) + "\n"; }
void FakeSerial::println(unsigned value, int) const { fake::board().serial += std::to_string(value) + "\n"; }

void SerialPrint_P(const char *text) { Serial.print(text); }
void SerialPrintln_P(const char *text) { Serial.println(text); }

bool SdReader::init() { return true; }
void SdReader::partialBlockRead(bool) {
    // Block reads are not simulated.
}
std::uint8_t SdReader::errorCode() const { return 0; }
std::uint8_t SdReader::errorData() const { return 0; }
bool FatVolume::init(const SdReader &) { return true; }
bool FatReader::openRoot(const FatVolume &) { return true; }
void FatReader::ls() const {
    for (const auto &file : fake::shield().card_files) {
        Serial.println(file.c_str());
    }
}
bool FatReader::open(const FatReader &, const char *name) {
    if (fake::shield().card_files.count(name) == 0) {
        return false;
    }
    m_name = name;
    return true;
}
bool WaveHC::create(const FatReader &file) {
    if (fake::shield().not_wav.count(file.name()) != 0) {
        return false;
    }
    m_file = file.name();
    return true;
}
void WaveHC::play() {
    fake::shield().played.push_back(m_file);
    isplaying = true;
}
void WaveHC::stop() {
    ++fake::shield().stops;
    isplaying = false;
}
