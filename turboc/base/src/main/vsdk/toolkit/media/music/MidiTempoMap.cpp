#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventMetaType.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"

static const double MICROSECONDS = 1000000.0;

const long MidiTempoMap::DEFAULT_TEMPO = 500000L;

MidiTempoMap::MidiTempoMap(const MidiSequence &sequence) : ticks(), starts(), tickLengths()
{
    long i;
    const long division = sequence.getDivision();
    if ((division & 0x8000L) != 0)
    {
        // The high byte is minus the frames of a second, and the low one the ticks of a frame
        const long framesPerSecond = 256 - (division >> 8);
        addTempo(0, 0.0, 1.0 / Math::max(1L, framesPerSecond * (division & 0xFF)));
        return;
    }
    const double ticksPerQuarter = Math::max(1L, division);
    addTempo(0, 0.0, DEFAULT_TEMPO / MICROSECONDS / ticksPerQuarter);
    const ArrayList<MidiEvent> events = sequence.getEventsInOrder();
    for (i = 0; i < events.size(); i++)
    {
        const MidiEvent &event = events.get(i);
        if (event.getMetaType() == MidiEventMetaType::TEMPO)
        {
            addTempo(event.getTick(), getSeconds(event.getTick()), event.getTempo() / MICROSECONDS / ticksPerQuarter);
        }
    }
}

void MidiTempoMap::addTempo(long tick, double start, double tickLength)
{
    ticks.add(tick);
    starts.add(start);
    tickLengths.add(tickLength);
}

double MidiTempoMap::getSeconds(double tick) const
{
    long tempo = ticks.size() - 1;
    while (tempo > 0 && ticks.get(tempo) > tick)
    {
        tempo--;
    }
    return starts.get(tempo) + (tick - ticks.get(tempo)) * tickLengths.get(tempo);
}

double MidiTempoMap::getTick(double seconds) const
{
    long tempo = starts.size() - 1;
    while (tempo > 0 && starts.get(tempo) > seconds)
    {
        tempo--;
    }
    return ticks.get(tempo) + (seconds - starts.get(tempo)) / tickLengths.get(tempo);
}
