// Host stand-in for the WaveHC library's WaveUtil.h: program-memory strings
// are ordinary strings and the print helpers write to the fake Serial.
#ifndef FAKE_WAVEUTIL_H
#define FAKE_WAVEUTIL_H

#include "Arduino.h"

void SerialPrint_P(const char *text);
void SerialPrintln_P(const char *text);

// Macros in the real library; functions do the same here.
inline const char *PSTR(const char *text) { return text; }
inline void PgmPrint(const char *text) { SerialPrint_P(text); }
inline void putstring(const char *text) { SerialPrint_P(text); }
inline void putstring_nl(const char *text) { SerialPrintln_P(text); }

#endif
