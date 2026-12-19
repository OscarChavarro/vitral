#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"

FmInstrumentBank::FmInstrumentBank(const ArrayList<FmInstrument> &inPrograms,
                                   const ArrayList<FmInstrument> &inPercussions, int inFirstPercussionKey)
    : programs(inPrograms), percussions(inPercussions), firstPercussionKey(inFirstPercussionKey)
{
}

long FmInstrumentBank::getProgramCount() const
{
    return programs.size();
}

const FmInstrument &FmInstrumentBank::getProgram(int program) const
{
    return programs.get(program);
}

long FmInstrumentBank::getInstrumentCount() const
{
    return programs.size() + percussions.size();
}

const FmInstrument &FmInstrumentBank::getInstrument(int index) const
{
    if (index < programs.size())
    {
        return programs.get(index);
    }
    return percussions.get(index - programs.size());
}

long FmInstrumentBank::getPercussionCount() const
{
    return percussions.size();
}

BOOLEAN FmInstrumentBank::hasPercussion(int key) const
{
    return key >= firstPercussionKey && key < firstPercussionKey + percussions.size();
}

const FmInstrument &FmInstrumentBank::getPercussion(int key) const
{
    return percussions.get(key - firstPercussionKey);
}
