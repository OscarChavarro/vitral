#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "AudioNoteSynthOptions.h"
#include "NoteSynthesizer.h"

constexpr int AudioNoteSynthOptions::DEFAULT_SAMPLE_RATE;

AudioNoteSynthOptions::AudioNoteSynthOptions():
    CommandLineOptionGroup("note", "Note options"),
    sampleRate("sample-rate", "HERTZ", "Samples per second of the sound made in memory.", DEFAULT_SAMPLE_RATE),
    frequency("frequency", "HERTZ", "Frequency of the sine wave; 440 is the note A (La).", NoteSynthesizer::CONCERT_PITCH),
    duration("duration", "SECONDS", "Length of the note: a third of attack, one of sustain and one of fade.", 1.0),
    output("output", "Wave file to write with the note, instead of playing it.", "")
{
    sampleRate.setShortName('r');
    sampleRate.setRange(8000, 192000);
    frequency.setShortName('f');
    frequency.setRange(20.0, 20000.0);
    duration.setShortName('d');
    duration.setRange(0.1, 60.0);
    output.setShortName('o');
    addOption(sampleRate);
    addOption(frequency);
    addOption(duration);
    addOption(output);
}

void
AudioNoteSynthOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Makes a note in memory, a mono sound with a sine wave under an envelope of attack, sustain and fade, and plays it on the sound card of the platform.");
    parser.addGroup(*this);
}

int
AudioNoteSynthOptions::getSampleRate() const {
    return sampleRate.getValue();
}

double
AudioNoteSynthOptions::getFrequency() const {
    return frequency.getValue();
}

double
AudioNoteSynthOptions::getDuration() const {
    return duration.getValue();
}

const java::String &
AudioNoteSynthOptions::getOutputFile() const {
    return output.getValue();
}
