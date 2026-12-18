#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiNote.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

MidiNote::MidiNote() : channel(0), key(0), velocity(0), startTick(0), endTick(0), eventIndex(0)
{
}

MidiNote::MidiNote(int inChannel, int inKey, int inVelocity, long inStartTick, long inEndTick, long inEventIndex)
    : channel(inChannel), key(inKey), velocity(inVelocity), startTick(inStartTick), endTick(inEndTick),
      eventIndex(inEventIndex)
{
}

ArrayList<MidiNote> MidiNote::notesOf(const MidiTrack &track)
{
    int at;
    long i;
    int key;
    // The tick where the note of each event ends, for the events that press a key
    ArrayList<long> endTicks;
    // The event that pressed each key of each channel and was not released yet
    ArrayList<long> pressedBy;
    for (at = 0; at < GeneralMidi::CHANNELS * GeneralMidi::KEYS; at++)
    {
        pressedBy.add(-1);
    }
    for (i = 0; i < track.getEventCount(); i++)
    {
        const MidiEvent &event = track.getEvent(i);
        const int firstKey = event.getChannel() * GeneralMidi::KEYS;
        endTicks.add(track.getLastTick());
        if (event.isKeyPress() || event.isKeyRelease())
        {
            release(pressedBy, firstKey + event.getData(0), endTicks, event.getTick());
            if (event.isKeyPress())
            {
                pressedBy.set(firstKey + event.getData(0), i);
            }
        }
        else if (silencesItsChannel(event))
        {
            for (key = 0; key < GeneralMidi::KEYS; key++)
            {
                release(pressedBy, firstKey + key, endTicks, event.getTick());
            }
        }
    }
    ArrayList<MidiNote> notes;
    for (i = 0; i < track.getEventCount(); i++)
    {
        const MidiEvent &event = track.getEvent(i);
        if (event.isKeyPress())
        {
            notes.add(
                MidiNote(event.getChannel(), event.getData(0), event.getData(1), event.getTick(), endTicks.get(i), i));
        }
    }
    return notes;
}

void MidiNote::release(ArrayList<long> &pressedBy, int at, ArrayList<long> &endTicks, long tick)
{
    if (pressedBy.get(at) >= 0)
    {
        endTicks.set(pressedBy.get(at), tick);
        pressedBy.set(at, -1);
    }
}

BOOLEAN MidiNote::silencesItsChannel(const MidiEvent &event)
{
    return event.getController() == MidiEventController::ALL_NOTES_OFF ||
           event.getController() == MidiEventController::ALL_SOUNDS_OFF;
}
