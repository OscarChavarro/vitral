#ifndef __SKETCHPAD_VISIBILITY_3__
#define __SKETCHPAD_VISIBILITY_3__

#include "java/util/ArrayList.h"

class SketchpadModel;
class SketchpadSegment3;
class SketchpadView3;

/**
Who knows which lines of a drawing are hidden by its solids. The session gives
it to the display generator; without it the views show all the lines.
*/
class SketchpadVisibility3 {
  public:
    virtual ~SketchpadVisibility3() = default;

    /**
    Divides in visible and hidden parts all the lines and sides of faces of a
    picture, with those of its instances (each picture inside itself only
    once).
    @param outSegments empty at the call
    @return false when it can not: then everything is shown
    */
    virtual bool classify(const SketchpadModel &model, int pictureId, const SketchpadView3 &view,
        java::ArrayList<SketchpadSegment3> &outSegments) = 0;
};

#endif
