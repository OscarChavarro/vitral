#ifndef __VSDK_MIDI_SEQUENCE__
#define __VSDK_MIDI_SEQUENCE__

#include "java/util/ArrayList.txx"

/**
The music of a Standard MIDI File: its format (0: one track; 1: tracks
played together; 2: sequences played one by one), its division (the ticks
of a quarter note, or SMPTE frames and ticks when its high bit is set), and
its tracks: the data of each MTrk chunk, delta times and events, without
the header of the chunk.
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
    ArrayList<ArrayList<unsigned char> > tracks;

  public:
    MidiSequence(long inFormat, long inDivision, const ArrayList<ArrayList<unsigned char> > &inTracks);

    long getFormat() const;
    long getDivision() const;
    long getTrackCount() const;
    const ArrayList<unsigned char> &getTrack(long track) const;
};

inline long MidiSequence::getFormat() const
{
    return format;
}

inline long MidiSequence::getDivision() const
{
    return division;
}

inline long MidiSequence::getTrackCount() const
{
    return ((long)(tracks.size()));
}

inline const ArrayList<unsigned char> &MidiSequence::getTrack(long track) const
{
    return tracks.get(track);
}

#endif
