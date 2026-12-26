#ifndef __BEAM_DRAW__
#define __BEAM_DRAW__

class BeamDisplayFile;

/**
Part of a display file traced during one frame: the segments
`[first, first + count)` of the file, during the simulated interval
`[windowStart, windowEnd]`. Times are relative to the start of the pass, so
the device only sees small numbers; `frameEnd` (same origin) is where the
deposited energy is aged to.
*/
class BeamDraw {
  private:
    /// BORROW: file of the display processor, valid until its next `execute`;
    /// never deleted here.
    const BeamDisplayFile *fileRef;
    long int first;
    long int count;
    double windowStart;
    double windowEnd;
    double frameEnd;
    /** False for the strokes that a storage tube shows without storing them */
    bool stored;

  public:
    BeamDraw()
        : fileRef(nullptr), first(0), count(0), windowStart(0.0), windowEnd(0.0),
          frameEnd(0.0), stored(true)
    {
    }

    /// BORROW: `inFileRef`: kept by the draw; must outlive it.
    BeamDraw(const BeamDisplayFile *inFileRef, long int inFirst, long int inCount,
        double inWindowStart, double inWindowEnd, double inFrameEnd)
        : fileRef(inFileRef), first(inFirst), count(inCount), windowStart(inWindowStart),
          windowEnd(inWindowEnd), frameEnd(inFrameEnd), stored(true)
    {
    }

    /// BORROW (return): file of the display processor; never deleted by the caller.
    const BeamDisplayFile *getFile() const { return fileRef; }
    long int getFirst() const { return first; }
    long int getCount() const { return count; }
    double getWindowStart() const { return windowStart; }
    double getWindowEnd() const { return windowEnd; }
    double getFrameEnd() const { return frameEnd; }
    bool isStored() const { return stored; }
    void setStored(bool value) { stored = value; }
};

#endif
