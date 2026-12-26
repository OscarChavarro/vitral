#ifndef __SKETCHPAD_ENTITY_KIND__
#define __SKETCHPAD_ENTITY_KIND__

/**
Kinds of the entities of a Sketchpad drawing. The numeric variable of each
kind (`getValueCount`) is what the constraint solver may change.
*/
class SketchpadEntityKind {
  public:
    enum Value {
        NONE = 0,
        POINT,
        LINE,
        ARC,
        INSTANCE,
        TEXT,
        DIGITS,
        SCALAR,
        DUMMY,
        CONSTRAINT,
        POINT3,
        LINE3,
        INSTANCE3,
        FACE3,
        SOLID3,
        COUNT
    };

    static const char *getName(Value kind);
    /**
    @return the kind with that name, or NONE
    */
    /// BORROW: `nameRef`: valid during the call; never deleted here.
    static Value fromName(const char *nameRef);

    /**
    @return numbers of the variable: 2 for a point `(x, y)`, 4 for the
    "4-things" `(s cos, s sin, x, y)`, 0 for the kinds that have no variable
    */
    static int getValueCount(Value kind);

    static bool isFourThing(Value kind) { return kind == INSTANCE || kind == TEXT || kind == DIGITS; }
    static bool isPoint(Value kind) { return kind == POINT || kind == DUMMY; }
    static bool is3D(Value kind) { return kind >= POINT3 && kind <= SOLID3; }
};

#endif
