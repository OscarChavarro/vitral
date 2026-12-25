#ifndef __DISPLAY_FILE__
#define __DISPLAY_FILE__

#include "java/util/ArrayList.h"

#include "model/BeamSegment.h"

/**
The "display file" of a calligraphic display: the ordered list of beam
strokes the display processor executes in one pass, with their timestamps
(`BeamSegment`). On a refresh display the pass is repeated; on a storage
tube it is written once.

Segments are in time order: `startTime - dwell` and `endTime` never decrease, so the
segments that a time window touches are a contiguous range
(`findRange`).
*/
class DisplayFile {
  public:
    DisplayFile();

    /** Unique per instance: identifies its device buffer */
    long getId() const;

    java::ArrayList<BeamSegment> &getSegments();
    const java::ArrayList<BeamSegment> &getSegments() const;

    /** Simulated seconds of one pass, including the blanked moves */
    double getDuration() const;
    void setDuration(double duration);

    /** Blanked jumps of the beam in one pass */
    int getMoveCount() const;
    void setMoveCount(int count);

    /** Visible trace length of one pass, in half screen heights */
    double getTraceLength() const;
    void setTraceLength(double length);

    /**
    Segments lit during `[windowStart, windowEnd]` (pass relative seconds).
    @return false when there is none
    */
    bool findRange(double windowStart, double windowEnd, long int &outFirst,
        long int &outCount) const;

  private:
    static long nextId;

    long id;
    java::ArrayList<BeamSegment> segments;
    double duration;
    int moveCount;
    double traceLength;
};

#endif
