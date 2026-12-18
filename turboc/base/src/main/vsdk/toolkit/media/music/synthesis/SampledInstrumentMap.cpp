#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

SampledInstrumentMap::SampledInstrumentMap()
{
    long i;
    for (i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        programFiles[i] = "";
    }
    for (i = 0; i < GeneralMidi::KEYS; i++)
    {
        percussionFiles[i] = "";
    }
}

const String &SampledInstrumentMap::getProgramFile(int program) const
{
    return programFiles[program];
}

void SampledInstrumentMap::setProgramFile(int program, const String &file)
{
    programFiles[program] = file;
}

const String &SampledInstrumentMap::getPercussionFile(int key) const
{
    return percussionFiles[key];
}

void SampledInstrumentMap::setPercussionFile(int key, const String &file)
{
    percussionFiles[key] = file;
}
