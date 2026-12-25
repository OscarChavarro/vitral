#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.h"

SampledInstrumentBank::SampledInstrumentBank(const SampledInstrumentMap &inMap) : map(inMap)
{
    int i;

    for (i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        programsRef[i] = NULL;
    }
    for (i = 0; i < GeneralMidi::KEYS; i++)
    {
        percussionsRef[i] = NULL;
    }
}

SampledInstrumentBank::~SampledInstrumentBank()
{
    long i;

    for (i = 0; i < instruments.size(); i++)
    {
        delete instruments.get(i);
    }
}

BOOLEAN SampledInstrumentBank::hasFile(const String &file) const
{
    long i;

    for (i = 0; i < files.size(); i++)
    {
        if (files.get(i).equals(file))
        {
            return TRUE;
        }
    }
    return FALSE;
}

void SampledInstrumentBank::addInstrument(const String &file, SampledInstrument *instrument)
{
    int i;

    files.add(file);
    instruments.add(instrument);
    for (i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        if (map.getProgramFile(i).equals(file))
        {
            programsRef[i] = instrument;
        }
    }
    for (i = 0; i < GeneralMidi::KEYS; i++)
    {
        if (map.getPercussionFile(i).equals(file))
        {
            percussionsRef[i] = instrument;
        }
    }
}

long SampledInstrumentBank::getInstrumentCount() const
{
    return instruments.size();
}

const String &SampledInstrumentBank::getFile(long index) const
{
    return files.get(index);
}

const SampledInstrument &SampledInstrumentBank::getInstrument(long index) const
{
    return *instruments.get(index);
}
