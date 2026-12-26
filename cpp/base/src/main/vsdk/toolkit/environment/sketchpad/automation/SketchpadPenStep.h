#ifndef __SKETCHPAD_PEN_STEP__
#define __SKETCHPAD_PEN_STEP__

#include "jackson/databind/JsonNode.h"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"

class SketchpadSession;

/**
A step of a script of the pen: a place, as `at: [x, y]` of the scope,
`page: [x, y]` of a flat picture, or `view` and `point: [x, y, z]` in a
picture in space; and a `button` that is pressed there.

In space it can also have `candidate`, the number of the thing that is taken
when there are many at the same place (0 the nearest); `free`, to take
nothing of what is there; and `along_ray`, for a movement in depth.
*/
class SketchpadPenStep {
  private:
    typedef jackson::databind::JsonNode JsonNode;

  public:
    static bool hasPlace(const JsonNode &step);
    /** Also prepares the pen for the movement to that place */
    static SketchpadResult findPlace(const JsonNode &step, SketchpadSession &session, double &outScopeX,
        double &outScopeY);
    /** The button of the step, if it has one, where the pen is */
    static SketchpadResult press(const JsonNode &step, SketchpadSession &session);
};

#endif
