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
    static constexpr int ONE_TRACK = 0;
    static constexpr int SIMULTANEOUS_TRACKS = 1;
    static constexpr int SEQUENTIAL_TRACKS = 2;

  private:
    int format;
    int division;
    java::ArrayList<java::ArrayList<unsigned char>> tracks;

  public:
    MidiSequence(int inFormat, int inDivision, const java::ArrayList<java::ArrayList<unsigned char>> &inTracks);

    int getFormat() const;
    int getDivision() const;
    int getTrackCount() const;
    const java::ArrayList<unsigned char> &getTrack(int track) const;
};

inline int MidiSequence::getFormat() const
{
    return format;
}

inline int MidiSequence::getDivision() const
{
    return division;
}

inline int MidiSequence::getTrackCount() const
{
    return static_cast<int>(tracks.size());
}

inline const java::ArrayList<unsigned char> &MidiSequence::getTrack(int track) const
{
    return tracks.get(track);
}

#endif
