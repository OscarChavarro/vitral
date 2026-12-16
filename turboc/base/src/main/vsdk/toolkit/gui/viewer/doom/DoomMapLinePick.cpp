#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePick.h"

DoomMapLinePick::DoomMapLinePick()
    : kind(MAP_LINE), line(-1), side(-1), position()
{
}

DoomMapLinePick::DoomMapLinePick(long inKind, long inLine, long inSide,
                                 const Vector3Dd& inPosition)
    : kind(inKind), line(inLine), side(inSide), position(inPosition)
{
}

long DoomMapLinePick::getKind() const
{
    return kind;
}

long DoomMapLinePick::getLine() const
{
    return line;
}

long DoomMapLinePick::getSide() const
{
    return side;
}

const Vector3Dd& DoomMapLinePick::getPosition() const
{
    return position;
}

String DoomMapLinePick::getNote(const String& array) const
{
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String note;

    if ( kind == BSP_EDGE ) {
        note = "BSP only, not in ";
    }
    else if ( kind == TRIANGULATION_EDGE ) {
        note = "Triangulation only, not in ";
    }
    else {
        return note;
    }
    note += array;
    note += "[]";
    return note;
}
