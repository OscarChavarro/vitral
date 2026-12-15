#ifndef __DOOM_LINE_SIDE_INDEX__
#define __DOOM_LINE_SIDE_INDEX__

#include "vsdk/toolkit/common/VSDK.h"

/**
The values of the side of a line (DoomLine::getFrontSide, DoomLine::getBackSide) that are not an index in
DoomMap::getLineSides().

C++ port note: a C++98 replacement of Java's enumeration
`vsdk.toolkit.environment.geometry.doom.DoomLineSideIndex`, which keeps the
`DoomLineSideIndex::NO_SIDE` syntax; the value of the constant is the field
`index` of the Java one, not its ordinal.
*/
class DoomLineSideIndex {
  public:
    enum Value {
        /** The line has not that side */
        NO_SIDE = -1
    };

    DoomLineSideIndex(Value v) : value(v) {}
    operator Value() const { return value; }

    /**
    The value in a record of the LINEDEFS lump
    */
    long getIndex() const { return (long)value; }

  private:
    Value value;
};

#endif
