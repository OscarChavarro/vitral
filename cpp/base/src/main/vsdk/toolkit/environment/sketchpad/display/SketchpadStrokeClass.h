#ifndef __SKETCHPAD_STROKE_CLASS__
#define __SKETCHPAD_STROKE_CLASS__

/**
What a stroke of the display file is part of.
*/
class SketchpadStrokeClass {
  public:
    enum Value {
        NORMAL = 0,
        CONSTRUCTION,
        GLYPH,
        TEXT,
        TRACKING,
        /** Behind a solid; dashed */
        HIDDEN,
        FRAME,
        COUNT
    };

    static const char *getName(Value value)
    {
        static const char *const NAMES[] = {"normal", "construction", "glyph", "text", "tracking", "hidden",
            "frame"};
        return NAMES[value];
    }
};

#endif
