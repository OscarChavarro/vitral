#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayChange.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"

static const long BUCKETS = 4096;

static long
findBucket(const SketchpadStroke &stroke)
{
    const double mixed = stroke.getStartX() * 7919.0 + stroke.getStartY() * 104729.0 + stroke.getEndX() * 1299709.0 +
        stroke.getEndY() * 15485863.0;
    return static_cast<long>(static_cast<unsigned long>(static_cast<long>(mixed)) % BUCKETS);
}

SketchpadDisplayChange::SketchpadDisplayChange(const SketchpadDisplayFile &previous,
    const SketchpadDisplayFile &current)
{
    // Lists of the previous strokes with the same bucket
    java::ArrayList<int> first(BUCKETS);
    java::ArrayList<int> next(previous.getStrokes().size());
    java::ArrayList<bool> kept(previous.getStrokes().size());
    for ( long i = 0; i < BUCKETS; i++ ) {
        first.add(-1);
    }
    for ( long i = 0; i < previous.getStrokes().size(); i++ ) {
        next.add(-1);
        kept.add(false);
    }
    for ( long i = previous.getStrokes().size() - 1; i >= 0; i-- ) {
        const long bucket = findBucket(previous.getStrokes().get(i));
        next.set(i, first.get(bucket));
        first.set(bucket, static_cast<int>(i));
    }
    for ( long i = 0; i < current.getStrokes().size(); i++ ) {
        const SketchpadStroke &stroke = current.getStrokes().get(i);
        int candidate = first.get(findBucket(stroke));
        while ( candidate >= 0 && (kept.get(candidate) || !(previous.getStrokes().get(candidate) == stroke)) ) {
            candidate = next.get(candidate);
        }
        if ( candidate >= 0 ) {
            kept.set(candidate, true);
        }
        else {
            added.add(static_cast<int>(i));
        }
    }
    for ( long i = 0; i < kept.size(); i++ ) {
        if ( !kept.get(i) ) {
            removed.add(static_cast<int>(i));
        }
    }
}
