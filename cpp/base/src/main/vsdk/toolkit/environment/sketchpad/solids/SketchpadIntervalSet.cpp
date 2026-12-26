#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadIntervalSet.h"

void
SketchpadIntervalSet::add(double start, double end)
{
    double low = java::Math::max(start, 0.0);
    double high = java::Math::min(end, 1.0);
    if ( !(high - low >= EPSILON) ) {
        return;
    }
    java::ArrayList<SketchpadInterval> result;
    bool placed = false;
    for ( long i = 0; i < intervals.size(); i++ ) {
        const SketchpadInterval &other = intervals.get(i);
        if ( other.getEnd() < low - EPSILON ) {
            result.add(other);
        }
        else if ( other.getStart() > high + EPSILON ) {
            if ( !placed ) {
                result.add(SketchpadInterval(low, high));
                placed = true;
            }
            result.add(other);
        }
        else {
            low = java::Math::min(low, other.getStart());
            high = java::Math::max(high, other.getEnd());
        }
    }
    if ( !placed ) {
        result.add(SketchpadInterval(low, high));
    }
    intervals = result;
}

void
SketchpadIntervalSet::add(const SketchpadIntervalSet &other)
{
    for ( long i = 0; i < other.intervals.size(); i++ ) {
        add(other.intervals.get(i).getStart(), other.intervals.get(i).getEnd());
    }
}

SketchpadIntervalSet
SketchpadIntervalSet::getComplement() const
{
    SketchpadIntervalSet result;
    double start = 0.0;
    for ( long i = 0; i <= intervals.size(); i++ ) {
        const double end = i < intervals.size() ? intervals.get(i).getStart() : 1.0;
        if ( end - start >= EPSILON ) {
            result.intervals.add(SketchpadInterval(start, end));
        }
        if ( i < intervals.size() ) {
            start = intervals.get(i).getEnd();
        }
    }
    return result;
}

SketchpadIntervalSet
SketchpadIntervalSet::subtract(const SketchpadIntervalSet &other) const
{
    SketchpadIntervalSet outside = getComplement();
    outside.add(other);
    return outside.getComplement();
}

double
SketchpadIntervalSet::getLength() const
{
    double length = 0.0;
    for ( long i = 0; i < intervals.size(); i++ ) {
        length += intervals.get(i).getLength();
    }
    return length;
}
