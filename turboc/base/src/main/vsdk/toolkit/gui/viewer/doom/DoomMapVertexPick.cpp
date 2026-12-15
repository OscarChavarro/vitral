#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPick.h"

DoomMapVertexPick::DoomMapVertexPick()
    : kind(MAP_VERTEX), vertex(-1), position()
{
}

DoomMapVertexPick::DoomMapVertexPick(long inKind, long inVertex,
                                     const Vector3Dd& inPosition)
    : kind(inKind), vertex(inVertex), position(inPosition)
{
}

long DoomMapVertexPick::getKind() const
{
    return kind;
}

long DoomMapVertexPick::getVertex() const
{
    return vertex;
}

const Vector3Dd& DoomMapVertexPick::getPosition() const
{
    return position;
}

String DoomMapVertexPick::getNote() const
{
    if ( kind == BSP_VERTEX ) {
        return String("BSP only, not in vertices[]");
    }
    if ( kind == TEXTURE_VERTEX ) {
        return String("Texture only, not in vertices[]");
    }
    return String();
}
