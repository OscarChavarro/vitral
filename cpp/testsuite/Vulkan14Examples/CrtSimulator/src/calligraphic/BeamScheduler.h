#ifndef __BEAM_SCHEDULER__
#define __BEAM_SCHEDULER__

#include "java/util/ArrayList.h"

#include "model/BeamLine.h"

class CrtSettings;
class DisplayFile;

/**
Turns a set of lines into a display file: the order in which the beam
traces them and the timestamp of every stroke.

Order: greedy nearest neighbour from the top left corner (where a pass
starts), following shared end points first, reversing a line when its far
end is nearer; it keeps blanked jumps short, as a display list compiler of
the time would.

Timing: strokes at the writing speed (constant beam velocity), blanked
jumps at the move speed plus the settling time of the deflection, a dwell
after each jump and at sharp corners (bright vertex dots on real vector
displays), and on a refresh display the final jump back to the first point.
*/
class BeamScheduler {
  public:
    BeamScheduler();

    /** Width over height of the tube face, to measure lengths on it */
    void setAspectRatio(double aspectRatio);
    void configure(const CrtSettings &settings);

    /**
    @param closedPass true on a refresh display (the pass ends back at its
    first point)
    @return a new display file, owned by the caller
    */
    DisplayFile *schedule(const java::ArrayList<BeamLine> &lines,
        bool closedPass) const;

  private:
    class EndPoint {
      public:
        long long key;
        int line;
        int end;
    };

    double distance(double x0, double y0, double x1, double y1) const;
    long long quantize(double x, double y) const;
    void order(const java::ArrayList<BeamLine> &lines,
        java::ArrayList<BeamLine> &outOrdered) const;

    double aspectRatio;
    double writeSpeed;
    double moveSpeed;
    double settleTime;
    double dwellAfterMove;
    double cornerDwell;
};

#endif
