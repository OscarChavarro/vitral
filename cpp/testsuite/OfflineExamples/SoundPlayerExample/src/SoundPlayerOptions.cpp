#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "SoundPlayerOptions.h"

SoundPlayerOptions::SoundPlayerOptions():
    CommandLineOptionGroup("soundPlayer", "Output options"),
    output("output", "Wave file to write with the sound, instead of playing it.", "")
{
    output.setShortName('o');
    addOption(output);
}

void
SoundPlayerOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Plays a wave file (WAV) of PCM samples, or a sound lump (DS* or DP*) of a WAD file of Doom, on the sound card of the platform.");
    parser.setOperandCount(1, 2);
    parser.addGroup(*this);
}

const java::String &
SoundPlayerOptions::getOutputFile() const {
    return output.getValue();
}
