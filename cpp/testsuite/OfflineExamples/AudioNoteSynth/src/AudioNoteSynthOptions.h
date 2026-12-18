#ifndef __AUDIO_NOTE_SYNTH_OPTIONS__
#define __AUDIO_NOTE_SYNTH_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

class CommandLineParser;

/**
The options of the program: the note, its samples and the wave file it writes,
if any
*/
class AudioNoteSynthOptions : public CommandLineOptionGroup {
  private:
    static constexpr int DEFAULT_SAMPLE_RATE = 44000;

    IntegerOption sampleRate;
    DoubleOption frequency;
    DoubleOption duration;
    FileOption output;

  public:
    AudioNoteSynthOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    int getSampleRate() const;
    double getFrequency() const;
    double getDuration() const;

    /**
    The wave file to write, or an empty name to play the note
    */
    const java::String &getOutputFile() const;
};

#endif
