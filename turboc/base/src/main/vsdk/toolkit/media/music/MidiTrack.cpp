#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/MidiEventMetaType.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

MidiTrack::MidiTrack() : events()
{
}

void MidiTrack::addEvent(const MidiEvent &event)
{
    events.add(event);
}

long MidiTrack::getEventCount() const
{
    return events.size();
}

const MidiEvent &MidiTrack::getEvent(long index) const
{
    return events.get(index);
}

long MidiTrack::getLastTick() const
{
    return events.isEmpty() ? 0 : events.get(events.size() - 1).getTick();
}

String MidiTrack::getName() const
{
    long i;
    for (i = 0; i < events.size(); i++)
    {
        if (events.get(i).getMetaType() == MidiEventMetaType::TRACK_NAME)
        {
            return events.get(i).getText();
        }
    }
    return "";
}
