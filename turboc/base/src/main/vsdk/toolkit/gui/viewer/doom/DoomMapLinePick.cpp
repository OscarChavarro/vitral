#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePick.h"

DoomMapLinePick::DoomMapLinePick()
    : kind(MAP_LINE), line(-1), position()
{
}

DoomMapLinePick::DoomMapLinePick(long inKind, long inLine,
                                 const Vector3Dd& inPosition)
    : kind(inKind), line(inLine), position(inPosition)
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

const Vector3Dd& DoomMapLinePick::getPosition() const
{
    return position;
}

String DoomMapLinePick::getNote() const
{
    if ( kind == BSP_EDGE ) {
        return String("BSP only, not in lineDefs[]");
    }
    if ( kind == TRIANGULATION_EDGE ) {
        return String("Triangulation only, not in lineDefs[]");
    }
    return String();
}
