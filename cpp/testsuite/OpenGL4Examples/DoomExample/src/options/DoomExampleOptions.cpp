#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "options/DoomExampleOptions.h"

const char *const DoomExampleOptions::DEFAULT_WAD_FILE = "../../../../etc/wad/doom.wad";
const char *const DoomExampleOptions::DEFAULT_SKY_FLAT = "F_SKY1";

DoomExampleOptions::DoomExampleOptions():
    CommandLineOptionGroup("doom", "Doom map viewer options"),
    map("map", "NAME", "First map to show (E1M1, MAP01); by default the first map of the file.", nullptr),
    sky("sky", "FLAT", "Flat of the ceilings of the sky, which are not drawn (Hexen: F_SKY, Strife: F_SKY001).",
        DEFAULT_SKY_FLAT),
    skyTexture("sky-texture", "NAME", "Sky texture of every map; by default the one of the Doom engine for each "
        "map (Strife: SKYMNT02).", nullptr),
    wadFile(DEFAULT_WAD_FILE)
{
    addOption(map);
    addOption(sky);
    addOption(skyTexture);
}

void
DoomExampleOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Shows the maps of the WAD file FILE.wad (by default etc/wad/doom.wad), where the player "
        "walks without a game. VITRAL has no WAD files: copy yours to etc/wad (doom.wad, or freedoom1.wad of "
        "Freedoom, https://freedoom.github.io/).");
    parser.setOperandCount(0, 1);
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

void
DoomExampleOptions::takeOperands(const CommandLineParseResult &result) {
    if ( result.getOperandCount() > 0 ) {
        wadFile = result.getOperand(0);
    }
}

const java::String &
DoomExampleOptions::getWadFile() const {
    return wadFile;
}

const java::String &
DoomExampleOptions::getMapName() const {
    return map.getValue();
}

const java::String &
DoomExampleOptions::getSkyFlat() const {
    return sky.getValue();
}

const java::String &
DoomExampleOptions::getSkyTexture() const {
    return skyTexture.getValue();
}
