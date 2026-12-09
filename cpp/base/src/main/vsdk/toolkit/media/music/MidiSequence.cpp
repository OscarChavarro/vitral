#include "vsdk/toolkit/media/music/MidiSequence.h"

constexpr int MidiSequence::ONE_TRACK;
constexpr int MidiSequence::SIMULTANEOUS_TRACKS;
constexpr int MidiSequence::SEQUENTIAL_TRACKS;

MidiSequence::MidiSequence(int inFormat, int inDivision,
                           const java::ArrayList<java::ArrayList<unsigned char>> &inTracks)
    : format(inFormat), division(inDivision), tracks(inTracks)
{
}
