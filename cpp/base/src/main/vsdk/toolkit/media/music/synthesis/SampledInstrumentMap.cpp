#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

SampledInstrumentMap::SampledInstrumentMap()
{
    for (int i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        programFiles[i] = "";
    }
    for (int i = 0; i < GeneralMidi::KEYS; i++)
    {
        percussionFiles[i] = "";
    }
}

const java::String &SampledInstrumentMap::getProgramFile(int program) const
{
    return programFiles[program];
}

void SampledInstrumentMap::setProgramFile(int program, const java::String &file)
{
    programFiles[program] = file;
}

const java::String &SampledInstrumentMap::getPercussionFile(int key) const
{
    return percussionFiles[key];
}

void SampledInstrumentMap::setPercussionFile(int key, const java::String &file)
{
    percussionFiles[key] = file;
}
