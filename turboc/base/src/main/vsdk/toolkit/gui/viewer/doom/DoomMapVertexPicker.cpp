#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPicker.h"

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"

const double DoomMapVertexPicker::GRAVITY = 24.0;
const double DoomMapVertexPicker::SAME_PLACE = 0.5;

DoomMapVertexPicker::DoomMapVertexPicker(
    const ArrayList<DoomMapVertexColumn>& inColumns)
    : columns(inColumns), modelVertices()
{
}

void DoomMapVertexPicker::addSurface(const DoomSurface& surface)
{
    long i;
    long kind = DoomMapVertexPick::BSP_VERTEX;

    if ( surface.getKind() == DoomSurface::WALL ) {
        kind = DoomMapVertexPick::TEXTURE_VERTEX;
    }
    for ( i = 0; i < surface.getVertices().size(); i++ ) {
        const Vector3Dd& position = surface.getVertices().get(i);
        if ( !isOfTheMap(position) ) {
            modelVertices.add(DoomMapVertexPick(kind, -1, position));
        }
    }
}

BOOLEAN DoomMapVertexPicker::isOfTheMap(const Vector3Dd& position) const
{
    long i;

    for ( i = 0; i < columns.size(); i++ ) {
        const double dx = columns.get(i).getPosition().x() - position.x();
        const double dy = columns.get(i).getPosition().y() - position.y();
        if ( dx * dx + dy * dy < SAME_PLACE * SAME_PLACE ) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN DoomMapVertexPicker::pick(Camera* cameraRef, double x, double y,
                               DoomMapVertexPick* outPickRef) const
{
    long i;
    long j;
    BOOLEAN picked = FALSE;
    double nearest = GRAVITY * GRAVITY;

    cameraRef->updateVectors();
    for ( i = 0; i < columns.size(); i++ ) {
        const DoomMapVertexColumn& column = columns.get(i);
        for ( j = column.getHeightCount() - 1; j >= 0; j-- ) {
            const Vector3Dd position(column.getPosition().x(),
                column.getPosition().y(), column.getHeight(j));
            const double distance = squaredDistance(cameraRef, position, x, y);
            if ( distance < nearest ) {
                nearest = distance;
                *outPickRef = DoomMapVertexPick(DoomMapVertexPick::MAP_VERTEX,
                    column.getIndex(), position);
                picked = TRUE;
            }
        }
    }
    for ( i = 0; i < modelVertices.size(); i++ ) {
        const double distance = squaredDistance(cameraRef,
            modelVertices.get(i).getPosition(), x, y);
        if ( distance < nearest ) {
            nearest = distance;
            *outPickRef = modelVertices.get(i);
            picked = TRUE;
        }
    }
    return picked;
}

double DoomMapVertexPicker::squaredDistance(Camera* cameraRef,
                                            const Vector3Dd& position,
                                            double x, double y)
{
    Vector3Dd pixel;
    if ( !cameraRef->projectPoint(position, &pixel) ) {
        return Double::MAX_VALUE;
    }
    return (pixel.x() - x) * (pixel.x() - x) +
        (pixel.y() - y) * (pixel.y() - y);
}
