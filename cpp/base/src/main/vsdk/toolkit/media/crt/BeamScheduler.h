#ifndef __BEAM_SCHEDULER__
#define __BEAM_SCHEDULER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/media/crt/BeamLine.h"
#include "vsdk/toolkit/media/crt/BeamOrder.h"
#include "vsdk/toolkit/media/crt/DisplayModel.h"

class CrtSettings;
class BeamDisplayFile;

/**
Turns a set of lines into a display file: the order in which the beam
traces them and the timestamp of every stroke.

Order (`BeamOrder`): by default, greedy nearest neighbour from the top left
corner (where a pass starts), following shared end points first, reversing a
line when its far end is nearer; it keeps blanked jumps short, as a display
list compiler of the time would. Lines without length or intensity are left
out in every order.

Timing: strokes at the writing speed (constant beam velocity), blanked
jumps at the move speed plus the settling time of the deflection, a dwell
after each jump and at sharp corners (bright vertex dots on real vector
displays), and on a refresh display the final jump back to the first point.
*/
class BeamScheduler {
  private:
    class EndPoint {
      public:
        long long key;
        int line;
        int end;
    };

    double aspectRatio;
    BeamOrder::Value beamOrder;
    int twinkleSeed;
    double writeSpeed;
    double moveSpeed;
    double settleTime;
    double dwellAfterMove;
    double cornerDwell;

    double distance(double x0, double y0, double x1, double y1) const;
    long long quantize(double x, double y) const;
    void selectVisible(const java::ArrayList<BeamLine> &lines,
        java::ArrayList<BeamLine> &outVisible) const;
    void orderGreedy(const java::ArrayList<BeamLine> &pending,
        java::ArrayList<BeamLine> &outOrdered) const;
    static void orderInterlaced(const java::ArrayList<BeamLine> &pending,
        java::ArrayList<BeamLine> &outOrdered);
    void orderTwinkle(java::ArrayList<BeamLine> &lines) const;
    void order(const java::ArrayList<BeamLine> &lines,
        java::ArrayList<BeamLine> &outOrdered) const;

  public:
    BeamScheduler();

    /** Width over height of the tube face, to measure lengths on it */
    void setAspectRatio(double aspectRatio);
    void setBeamOrder(BeamOrder::Value value);
    /** Takes the order, and the speeds and times of a display of this model */
    void configure(const CrtSettings &settings, DisplayModel::Value model);

    /**
    @param closedPass true on a refresh display (the pass ends back at its
    first point)
    */
    /// OWN (return): new display file; the caller deletes it.
    BeamDisplayFile *schedule(const java::ArrayList<BeamLine> &lines,
        bool closedPass) const;
};

#endif
