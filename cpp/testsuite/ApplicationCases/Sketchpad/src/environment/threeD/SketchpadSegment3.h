#ifndef __SKETCHPAD_SEGMENT_3__
#define __SKETCHPAD_SEGMENT_3__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A part of a line that is completely visible or completely hidden in a view.
*/
class SketchpadSegment3 {
  private:
    Vector3Dd start;
    Vector3Dd end;
    int entityId;
    java::ArrayList<int> path;
    bool visible;

  public:
    SketchpadSegment3() : entityId(0), visible(true) {}
    /** @param inPath see `getPath` */
    SketchpadSegment3(const Vector3Dd &inStart, const Vector3Dd &inEnd, int inEntityId,
        const java::ArrayList<int> &inPath, bool inVisible)
        : start(inStart), end(inEnd), entityId(inEntityId), path(inPath), visible(inVisible)
    {
    }

    /** Ends, in the space of the picture that is seen */
    const Vector3Dd &getStart() const { return start; }
    const Vector3Dd &getEnd() const { return end; }
    /** @return the line or face it is part of, in its own picture */
    int getEntityId() const { return entityId; }
    /** @return the instances from the picture that is seen to that of the entity; empty for its own things */
    const java::ArrayList<int> &getPath() const { return path; }
    bool isVisible() const { return visible; }
};

#endif
