#ifndef __SKETCHPAD_INTERVAL_SET__
#define __SKETCHPAD_INTERVAL_SET__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadInterval.h"

/**
Parts of the interval 0..1, in order and apart. As the epsilon policy of the
hidden lines says, a part shorter than `EPSILON` is nothing, and two parts
with less than that between them are one.
*/
class SketchpadIntervalSet {
  private:
    java::ArrayList<SketchpadInterval> intervals;

  public:
    static constexpr double EPSILON = 1e-9;

    SketchpadIntervalSet() {}
    const java::ArrayList<SketchpadInterval> &getIntervals() const { return intervals; }
    bool isEmpty() const { return intervals.isEmpty(); }
    /** Union with an interval, cut to 0..1 */
    void add(double start, double end);
    void add(const SketchpadIntervalSet &other);
    /** @return what is left of 0..1 */
    SketchpadIntervalSet getComplement() const;
    /** @return the parts of this set that are not in the other */
    SketchpadIntervalSet subtract(const SketchpadIntervalSet &other) const;
    double getLength() const;
};

#endif
