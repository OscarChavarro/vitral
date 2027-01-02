#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/environment/acoustics/AcousticMedium.h"
#include "vsdk/toolkit/render/auralization/AcousticSynthesizer.h"
#include "AuralizationOfflineOptions.h"

AuralizationOfflineOptions::AuralizationOfflineOptions():
    CommandLineOptionGroup("auralization", "Auralization options"),
    space("space", "Divided space of the scene, exported with whole walls.", "../../../../etc/acoustics/box.bsp.json"),
    environment("environment", "Sources and microphones of the scene.",
        "../../../../etc/acoustics/box.environment.json"),
    materials("materials", "Acoustic materials.", "../../../../etc/acoustics/materials.json"),
    sound("sound", "Wave file that the sources play, recorded without echoes. Its channels are mixed into one.",
        "../../../../etc/sounds/arpeggio.wav"),
    output("output", "Wave file to write, with a channel for each microphone.", "auralization.wav"),
    source("source", "ID", "The only source that sounds. Without it, all of them sound.", ""),
    receivers("receivers", "ID", "The set of microphones that hears. Without it, the first one.", ""),
    fullScalePressure("full-scale-pressure", "PASCALS", "Pressure of the largest sample of the output.", 1.0),
    speedOfSound("speed-of-sound", "METERS_PER_SECOND", "Speed of the sound in the air.",
        AcousticMedium().getSpeedOfSound()),
    minimumDistance("minimum-distance", "METERS", "A source that is nearer is heard as from this distance.",
        AcousticSynthesizer::DEFAULT_MINIMUM_DISTANCE)
{
    output.setShortName('o');
    fullScalePressure.setRange(1.0e-6, 1.0e6);
    speedOfSound.setRange(1.0, 10000.0);
    minimumDistance.setRange(0.001, 100.0);
    addOption(space);
    addOption(environment);
    addOption(materials);
    addOption(sound);
    addOption(output);
    addOption(source);
    addOption(receivers);
    addOption(fullScalePressure);
    addOption(speedOfSound);
    addOption(minimumDistance);
}

void
AuralizationOfflineOptions::configure(CommandLineParser &parser) {
    parser.setDescription(
        "Writes a wave file with what the microphones of a virtual space hear: "
        "the direct sound of its sources, without reflections.");
    parser.addGroup(*this);
}
