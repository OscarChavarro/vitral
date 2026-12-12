#ifndef __DOOM_THING_SHAPE__
#define __DOOM_THING_SHAPE__

#include "vsdk/toolkit/common/VSDK.h"

/**
The outline of the block that stands for a thing of a map of the Doom engine (DoomMapThingPainter), seen from
above: an arrow that points where the thing faces, a star of six points, a cross, a diamond, a square, an octagon
or a triangle

C++ port note: a C++98 replacement of Java's enumeration
`vsdk.toolkit.render.doom.DoomMapThingShape`, which keeps the
`DoomMapThingShape::ARROW` syntax. The ordinal of a constant is its value,
Java's `values()[i]` is `DoomMapThingShape((DoomMapThingShape::Value)i)` and
`values().length` is COUNT.
*/
class DoomMapThingShape {
  public:
    enum Value {
        ARROW,
        STAR,
        CROSS,
        DIAMOND,
        SQUARE,
        OCTAGON,
        TRIANGLE
    };

    /// The number of constants, as the length of Java's `values()`
    enum { COUNT = 7 };

    DoomMapThingShape() : value(ARROW) {}
    DoomMapThingShape(Value v) : value(v) {}
    operator Value() const { return value; }

  private:
    Value value;
};

#endif
