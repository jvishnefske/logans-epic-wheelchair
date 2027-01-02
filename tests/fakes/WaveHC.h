// Host stand-in for the WaveHC library (Adafruit Wave Shield): an SD card
// whose files are a set of names, and a player that records what it plays.
#ifndef FAKE_WAVEHC_H
#define FAKE_WAVEHC_H

#include <functional>
#include <set>
#include <string>
#include <vector>

#include "Arduino.h"

namespace fake {
/** The SD card and the player. */
struct Shield {
    /** Names of the files on the card, as the sketch spells them. */
    std::set<std::string, std::less<>> card_files;
    /** Files that are on the card but are not valid WAV files. */
    std::set<std::string, std::less<>> not_wav;
    /** The file the wave was last created from. */
    std::string loaded;
    /** Files a wave was started from, in order. */
    std::vector<std::string> played;
    /** Number of WaveHC::stop() calls. */
    int stops = 0;
    /** When set, the card does not initialise. */
    bool card_fails = false;
    /** The error code and data the card reports (0: no error). */
    std::uint8_t card_error_code = 0;
    std::uint8_t card_error_data = 0;
};

/** The one shield the fake library acts on. */
Shield &shield();
/** Empties the card and forgets what was played. */
void reset_audio();
} // namespace fake

class SdReader {
  public:
    bool init();
    void partialBlockRead(bool enabled) const;
    std::uint8_t errorCode() const;
    std::uint8_t errorData() const;
    /** Whether init() has run, as a volume on the card needs. */
    bool initialised() const { return m_initialised; }

  private:
    bool m_initialised = false;
};

class FatVolume {
  public:
    bool init(const SdReader &card);
    /** Whether init() found the partition, as opening its root needs. */
    bool mounted() const { return m_mounted; }

  private:
    bool m_mounted = false;
};

class FatReader {
  public:
    bool openRoot(const FatVolume &volume) const;
    void ls() const;
    bool open(const FatReader &dir, const char *name);
    const std::string &name() const { return m_name; }

  private:
    std::string m_name;
};

// The file a wave is created from is kept in fake::shield().loaded, so that
// isplaying, which the sketch reads as the real library's public member, is
// the class's only data.
class WaveHC {
  public:
    bool isplaying = false;
    bool create(const FatReader &file) const;
    void play();
    void stop();
};

#endif
