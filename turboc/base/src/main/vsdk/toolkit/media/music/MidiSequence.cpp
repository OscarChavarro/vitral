#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"

MidiSequence::MidiSequence(long inFormat, long inDivision, const ArrayList<MidiTrack> &inTracks)
    : format(inFormat), division(inDivision), tracks(inTracks)
{
}

long MidiSequence::getTrackCount() const
{
    return tracks.size();
}

const MidiTrack &MidiSequence::getTrack(long track) const
{
    return tracks.get(track);
}

long MidiSequence::getLastTick() const
{
    long i;
    long last = 0;
    for (i = 0; i < tracks.size(); i++)
    {
        last = Math::max(last, tracks.get(i).getLastTick());
    }
    return last;
}

ArrayList<MidiEvent> MidiSequence::getEventsInOrder() const
{
    long i;
    ArrayList<long> next;
    for (i = 0; i < tracks.size(); i++)
    {
        next.add(0);
    }
    ArrayList<MidiEvent> ordered;
    for (;;)
    {
        long first = -1;
        for (i = 0; i < tracks.size(); i++)
        {
            if (next.get(i) < tracks.get(i).getEventCount() &&
                (first < 0 || eventAt(i, next).getTick() < eventAt(first, next).getTick()))
            {
                first = i;
            }
        }
        if (first < 0)
        {
            return ordered;
        }
        ordered.add(eventAt(first, next));
        next.set(first, next.get(first) + 1);
    }
}

const MidiEvent &MidiSequence::eventAt(long track, const ArrayList<long> &next) const
{
    return tracks.get(track).getEvent(next.get(track));
}
