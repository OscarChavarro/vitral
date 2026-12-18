#ifndef __VSDK_MIDI_NOTE__
#define __VSDK_MIDI_NOTE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"

class MidiEvent;
class MidiTrack;

/**
A note of a `MidiTrack`: a key of a channel from the event that presses it to
the one that releases it, presses it again or silences its channel, or to the
end of the track

C++ port of Java's `vsdk.toolkit.media.music.MidiNote`.
*/
class MidiNote
{
  private:
    int channel;
    int key;
    int velocity;
    long startTick;
    long endTick;
    long eventIndex;

    static void release(ArrayList<long> &pressedBy, int at, ArrayList<long> &endTicks, long tick);

    static BOOLEAN silencesItsChannel(const MidiEvent &event);

  public:
    // Only used by ArrayList
    MidiNote();

    MidiNote(int inChannel, int inKey, int inVelocity, long inStartTick, long inEndTick, long inEventIndex);

    /**
    The notes of a track, in the order in which they start
    */
    static ArrayList<MidiNote> notesOf(const MidiTrack &track);

    int getChannel() const;

    int getKey() const;

    int getVelocity() const;

    long getStartTick() const;

    long getEndTick() const;

    /**
    The index in its track of the event that presses the key
    */
    long getEventIndex() const;
};

inline int MidiNote::getChannel() const
{
    return channel;
}

inline int MidiNote::getKey() const
{
    return key;
}

inline int MidiNote::getVelocity() const
{
    return velocity;
}

inline long MidiNote::getStartTick() const
{
    return startTick;
}

inline long MidiNote::getEndTick() const
{
    return endTick;
}

inline long MidiNote::getEventIndex() const
{
    return eventIndex;
}

#endif
