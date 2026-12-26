#ifndef __SKETCHPAD_MODE__
#define __SKETCHPAD_MODE__

/**
How near the program stays to those of 1963. The mode limits the commands and
never changes the drawing.
*/
class SketchpadMode {
  public:
    enum Value {
        /** Only what the thesis of Sutherland has */
        HISTORICAL_1963 = 0,
        /** With the drawings in space of Johnson and the solids of Roberts */
        SYNTHESIS_1963,
        /** Everything */
        VITRAL
    };

    static const char *getName(Value value)
    {
        static const char *const NAMES[] = {"historical-1963", "synthesis-1963", "vitral"};
        return NAMES[value];
    }
};

#endif
