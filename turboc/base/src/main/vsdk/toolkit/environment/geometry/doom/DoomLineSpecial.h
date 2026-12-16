#ifndef __DOOM_LINE_SPECIAL__
#define __DOOM_LINE_SPECIAL__

#include "vsdk/toolkit/common/VSDK.h"

/**
The specials of a record of the LINEDEFS lump (DoomLine::getSpecial) that change how the line is drawn without any
action of the player. The other ones (doors, lifts, exits...) are kept in the number, and each game gives them a
meaning.

C++ port note: a C++98 replacement of Java's enumeration
`vsdk.toolkit.environment.geometry.doom.DoomLineSpecial`, which keeps the
`DoomLineSpecial::SCROLL_FRONT_SIDE` syntax; the value of the constant is the
field `number` of the Java one, not its ordinal.
*/
class DoomLineSpecial {
  public:
    enum Value {
        /** The textures of its front side move one texel to the left in each tic */
        SCROLL_FRONT_SIDE = 48
    };

    DoomLineSpecial(Value v) : value(v) {}
    operator Value() const { return value; }

    /**
    The number of the special in the line
    */
    long getNumber() const { return (long)value; }

    /**
    Whether the special of a line is this one
    */
    BOOLEAN isSpecial(long special) const { return special == getNumber(); }

  private:
    Value value;
};

#endif
