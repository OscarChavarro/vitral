#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollValues.h"

PianoRollValues::PianoRollValues(int inFirstValue) : firstValue(inFirstValue), times(), values()
{
}

void PianoRollValues::addChange(double time, int value)
{
    times.add(time);
    values.add(value);
}

long PianoRollValues::getChangeCount() const
{
    return times.size();
}

int PianoRollValues::getValueAt(double time) const
{
    long i;
    int value = firstValue;
    for (i = 0; i < times.size() && times.get(i) <= time; i++)
    {
        value = values.get(i);
    }
    return value;
}
