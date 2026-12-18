#ifndef __VSDK_MIDI_SEQUENCE__
#define __VSDK_MIDI_SEQUENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiTrack.h"

class MidiEvent;

/**
The music of a Standard MIDI File, whatever the format it was read from: its
format (0: one track; 1: tracks played together; 2: sequences played one by
one), its division (the ticks of a quarter note, or SMPTE frames and ticks
when its high bit is set), and its tracks of events.

`MidiTempoMap` gives the seconds of its ticks, `MidiNote` its notes, and
`MidiPlayer` plays it.

C++ port of Java's `vsdk.toolkit.media.music.MidiSequence`.
*/
class MidiSequence
{
  public:
    enum { ONE_TRACK = 0 };
    enum { SIMULTANEOUS_TRACKS = 1 };
    enum { SEQUENTIAL_TRACKS = 2 };

  private:
    long format;
    long division;
    ArrayList<MidiTrack> tracks;

    const MidiEvent &eventAt(long track, const ArrayList<long> &next) const;

  public:
    MidiSequence(long inFormat, long inDivision, const ArrayList<MidiTrack> &inTracks);

    long getFormat() const;

    long getDivision() const;

    long getTrackCount() const;

    const MidiTrack &getTrack(long track) const;

    /**
    The tick where the last track ends
    */
    long getLastTick() const;

    /**
    Every event of the tracks in the order in which they are played: by their
    ticks, and at the same tick the ones of the first tracks before
    */
    ArrayList<MidiEvent> getEventsInOrder() const;
};

inline long MidiSequence::getFormat() const
{
    return format;
}

inline long MidiSequence::getDivision() const
{
    return division;
}

#endif
