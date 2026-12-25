#ifndef __BEAM_DRAW__
#define __BEAM_DRAW__

class DisplayFile;

/**
Part of a display file traced during one frame: the segments
`[first, first + count)` of `file`, during the simulated interval
`[windowStart, windowEnd]`. Times are relative to the start of the pass, so
the device only sees small numbers; `frameEnd` (same origin) is where the
deposited energy is aged to.
*/
class BeamDraw {
  public:
    const DisplayFile *file;
    long int first;
    long int count;
    double windowStart;
    double windowEnd;
    double frameEnd;

    BeamDraw()
        : file(nullptr), first(0), count(0), windowStart(0.0), windowEnd(0.0),
          frameEnd(0.0)
    {
    }
};

#endif
