#ifndef __SKETCHPAD_SOLID_LINE_CLASS__
#define __SKETCHPAD_SOLID_LINE_CLASS__

/**
How a part of an edge is seen, in the words of Appel.
*/
class SketchpadSolidLineClass {
  public:
    enum Value {
        /** One of its two faces looks to the eye: border of the solid in the picture */
        CONTOUR = 0,
        /** Its two faces look to the eye */
        VISIBLE,
        HIDDEN
    };

    static const char *getName(Value value)
    {
        static const char *const NAMES[] = {"contour", "visible", "hidden"};
        return NAMES[value];
    }
};

#endif
