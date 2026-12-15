#ifndef __DOOM_LINE_FLAG__
#define __DOOM_LINE_FLAG__

#include "vsdk/toolkit/common/VSDK.h"

/**
The flags of a record of the LINEDEFS lump (DoomLine::getFlags) that the engine itself uses; each one is a bit. The
other bits are kept in the number, and each game gives them a meaning.

C++ port note: a C++98 replacement of Java's enumeration
`vsdk.toolkit.environment.geometry.doom.DoomLineFlag`, which keeps the
`DoomLineFlag::BLOCKS` syntax; the value of each constant is the field `mask`
of the Java one, not its ordinal.
*/
class DoomLineFlag {
  public:
    enum Value {
        /** It blocks the moves */
        BLOCKS = 1,
        /** It blocks the moves of the monsters */
        BLOCKS_MONSTERS = 2,
        /** It has two sides */
        TWO_SIDED = 4,
        /** Its upper texture hangs from the ceiling of its front sector */
        UPPER_TEXTURE_UNPEGGED = 8,
        /** Its lower texture (or its middle texture) is placed from the bottom */
        LOWER_TEXTURE_UNPEGGED = 16,
        /** The automap shows it as a wall of one side (the secret doors, ML_SECRET) */
        SECRET = 32
    };

    DoomLineFlag(Value v) : value(v) {}
    operator Value() const { return value; }

    /**
    The bit of the flag in the flags of a line
    */
    long getMask() const { return (long)value; }

    /**
    Whether the flags of a line have this one
    */
    BOOLEAN isIn(long flags) const { return (flags & getMask()) != 0; }

  private:
    Value value;
};

#endif
