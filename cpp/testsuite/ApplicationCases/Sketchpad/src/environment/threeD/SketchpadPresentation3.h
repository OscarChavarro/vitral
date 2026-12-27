#ifndef __SKETCHPAD_PRESENTATION_3__
#define __SKETCHPAD_PRESENTATION_3__

/**
How a view shows the lines that are behind the solids. It changes neither the
drawing nor what the pen finds.
*/
class SketchpadPresentation3 {
  public:
    enum Value {
        /** Everything is seen */
        WIREFRAME = 0,
        /** The hidden lines are not shown */
        VISIBLE_LINES,
        /** The hidden lines are dashed */
        DASHED_HIDDEN,
        COUNT
    };

    static const char *getName(Value value)
    {
        static const char *const NAMES[] = {"wireframe", "visible_lines", "dashed_hidden"};
        return NAMES[value];
    }
};

#endif
