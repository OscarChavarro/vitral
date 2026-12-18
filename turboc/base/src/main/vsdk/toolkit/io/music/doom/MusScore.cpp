#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/music/doom/MusScore.h"

MusScore::MusScore(const MusHeader &inHeader, const MidiSequence &inSequence, const ArrayList<long> &inEventIndexes)
    : header(inHeader), sequence(inSequence), eventIndexes(inEventIndexes)
{
}

long MusScore::getEventCount() const
{
    return eventIndexes.size();
}

long MusScore::getMidiEventOf(long event) const
{
    return eventIndexes.get(event);
}

long MusScore::findEventOf(long midiEvent) const
{
    // The indexes grow
    long first = 0;
    long last = eventIndexes.size() - 1;
    while (first <= last)
    {
        const long middle = (first + last) / 2;
        const long found = eventIndexes.get(middle);
        if (found == midiEvent)
        {
            return middle;
        }
        if (found < midiEvent)
        {
            first = middle + 1;
        }
        else
        {
            last = middle - 1;
        }
    }
    return -1;
}
