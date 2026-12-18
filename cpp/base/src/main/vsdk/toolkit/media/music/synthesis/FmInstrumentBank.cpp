#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"

FmInstrumentBank::FmInstrumentBank(const java::ArrayList<FmInstrument> &inPrograms,
                                   const java::ArrayList<FmInstrument> &inPercussions, int inFirstPercussionKey)
    : programs(inPrograms), percussions(inPercussions), firstPercussionKey(inFirstPercussionKey)
{
}

int FmInstrumentBank::getProgramCount() const
{
    return static_cast<int>(programs.size());
}

const FmInstrument &FmInstrumentBank::getProgram(int program) const
{
    return programs.get(program);
}

int FmInstrumentBank::getPercussionCount() const
{
    return static_cast<int>(percussions.size());
}

bool FmInstrumentBank::hasPercussion(int key) const
{
    return key >= firstPercussionKey && key < firstPercussionKey + static_cast<int>(percussions.size());
}

const FmInstrument &FmInstrumentBank::getPercussion(int key) const
{
    return percussions.get(key - firstPercussionKey);
}
