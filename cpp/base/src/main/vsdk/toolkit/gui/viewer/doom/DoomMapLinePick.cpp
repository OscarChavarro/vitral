#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePick.h"

constexpr int DoomMapLinePick::MAP_LINE;
constexpr int DoomMapLinePick::BSP_EDGE;
constexpr int DoomMapLinePick::TRIANGULATION_EDGE;

DoomMapLinePick::DoomMapLinePick()
    : kind(MAP_LINE), line(-1), position()
{
}

DoomMapLinePick::DoomMapLinePick(int inKind, int inLine,
                                 const Vector3Dd& inPosition)
    : kind(inKind), line(inLine), position(inPosition)
{
}

int DoomMapLinePick::getKind() const
{
    return kind;
}

int DoomMapLinePick::getLine() const
{
    return line;
}

const Vector3Dd& DoomMapLinePick::getPosition() const
{
    return position;
}

java::String DoomMapLinePick::getNote() const
{
    if ( kind == BSP_EDGE ) {
        return java::String("BSP only, not in lineDefs[]");
    }
    if ( kind == TRIANGULATION_EDGE ) {
        return java::String("Triangulation only, not in lineDefs[]");
    }
    return java::String();
}
