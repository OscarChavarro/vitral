#include "vsdk/toolkit/media/music/MidiSequence.h"


MidiSequence::MidiSequence(long inFormat, long inDivision,
                           const ArrayList<ArrayList<unsigned char> > &inTracks)
    : format(inFormat), division(inDivision), tracks(inTracks)
{
}
