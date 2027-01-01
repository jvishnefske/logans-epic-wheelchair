// Host stand-in for the parts of the Arduino core the sketches use. Pin
// state, the clock and the serial output are plain variables that the tests
// read and set (see fake_arduino.cpp).
#ifndef FAKE_ARDUINO_H
#define FAKE_ARDUINO_H

#include <array>
#include <cstdint>
#include <cstring>
#include <string>

using boolean = bool;

constexpr int LOW = 0;
constexpr int HIGH = 1;
constexpr int INPUT = 0;
constexpr int OUTPUT = 1;
constexpr int INPUT_PULLUP = 2;
constexpr int HEX = 16;

// Analog pins as numbered on an Arduino Uno.
constexpr int A0 = 14;
constexpr int A1 = 15;
constexpr int A2 = 16;
constexpr int A3 = 17;
constexpr int A4 = 18;
constexpr int A5 = 19;

namespace fake {
constexpr std::size_t pin_count = 20;
using Pins = std::array<int, pin_count>;

/** The board as the sketches see it. */
struct Board {
    /** Last mode set with pinMode, or -1 if never set. */
    Pins pin_mode{};
    /** Level last written (digitalWrite) or PWM value (analogWrite). */
    Pins pin_output{};
    /** Level digitalRead returns. */
    Pins pin_input{};
    /** Number of writes to each pin. */
    Pins pin_writes{};
    /** The clock, in microseconds; delay() and delayMicroseconds() advance it. */
    unsigned long micros_now = 0;
    /** Everything printed to Serial. */
    std::string serial;
};

/** The one board the fake Arduino functions act on. */
Board &board();
/** Puts every pin and the clock back to power-on state. */
void reset();
} // namespace fake

unsigned long millis();
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);
void pinMode(int pin, int mode);
void digitalWrite(int pin, int value);
int digitalRead(int pin);
void analogWrite(int pin, int value);

/** Serial port: what is printed is appended to fake::board().serial. */
class FakeSerial {
  public:
    void begin(long baud) const;
    void print(const char *text) const;
    void print(unsigned value, int base) const;
    void println(const char *text) const;
    void println(unsigned value, int base) const;
};
extern const FakeSerial Serial;

#endif
