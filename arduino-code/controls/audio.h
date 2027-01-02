#include <WaveHC.h>
#include <WaveUtil.h>

/*
 * Define macro to put error messages in flash memory
 */
#define error(msg) error_P(PSTR(msg))

// The Wave Shield's SD card and player. The sketch has one Audio, so there
// is one of each, as the shield has.
class Audio {
  private:
    SdReader card;    // This object holds the information for the card
    FatVolume vol;    // This holds the information for the partition on the card
    FatReader root;   // This holds the information for the volumes root directory
    FatReader file;   // This object represent the WAV file
    WaveHC wave;      // This is the only wave (audio) object, since we will only play one at a time
    char* lastPlay = nullptr;

    /*
     * print error message and halt if SD I/O error, great for debugging!
     */
    void sdErrorCheck() {
      if (!card.errorCode()) return;
      PgmPrint("\r\nSD I/O error: ");
      Serial.print(card.errorCode(), HEX);
      PgmPrint(", ");
      Serial.println(card.errorData(), HEX);
      while(true);
    }

    /*
     * print error message and halt
     */
    [[noreturn]] void error_P(const char *str) {
      PgmPrint("Error: ");
      SerialPrint_P(str);
      sdErrorCheck();
      while(true);
    }

  public:
    //////////////////////////////////// SETUP
    void setup() {
      // try card.init(true) if errors occur on V1.0 Wave Shield
      if (!card.init()) {
        error("Card init. failed!");
      }
      // enable optimize read - some cards may timeout
      card.partialBlockRead(true);
      
      if (!vol.init(card)) {
        error("No partition!");
      }
      if (!root.openRoot(vol)) {
        error("Couldn't open root"); return;
      }
      putstring_nl("Files found:");
      root.ls();
    }
  
    void play(char *name) {
      // see if the wave object is currently doing something
      if (wave.isplaying) {// already playing something, so stop it!
        wave.stop(); // stop it
      }

      // look in the root directory and open the file
      if (!file.open(root, name)) {
        putstring("Couldn't open file ");
        Serial.print(name);
        return;
      }
      
      // OK read the file and turn it into a wave object
      if (!wave.create(file)) {
        putstring_nl("Not a valid WAV"); return;
      }
      
      lastPlay = name;
      // ok time to play! start playback
      wave.play();
    }

    // Stops name if it is the sound playing, else plays it. Returns
    // whether a sound is playing afterwards.
    bool toggle(char *name){
      if(lastPlay != nullptr && strcmp(lastPlay, name) == 0 && wave.isplaying){
        wave.stop();
      }else{
        play(name);
      }
      return wave.isplaying;
    }

    void stop(){
      wave.stop();
    }

    bool isPlaying() const {
      return wave.isplaying;
    }
};
