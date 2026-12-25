#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"

DoomLineSideElevation::DoomLineSideElevation(const DoomMap &map, const DoomMapMedia &media, long line, long side)
    : lineSide(0), length(0.0), floor(0.0), ceiling(0.0), parts()
{
    long i;
    const DoomLine &l = map.getLines().get(line);
    const Vector2Di &start = map.getVertices().get(side == 0 ? l.getStartVertex() : l.getEndVertex());
    const Vector2Di &end = map.getVertices().get(side == 0 ? l.getEndVertex() : l.getStartVertex());
    const DoomSector &sector = map.getSectors().get(map.getLineSector(line, side));

    lineSide = l.getSide(side);
    length = distance(start, end.x(), end.y());
    floor = sector.getFloorHeight();
    ceiling = sector.getCeilingHeight();
    const DoomLineSide &record = map.getLineSides().get(lineSide);
    textureNames[DoomMapDynamicState::UPPER] = record.getUpperTexture();
    textureNames[DoomMapDynamicState::MIDDLE] = record.getMiddleTexture();
    textureNames[DoomMapDynamicState::LOWER] = record.getLowerTexture();
    const DoomMapSurfaces surfaces = DoomMapSurfaces::ofLineSide(map, media, line, side);
    for ( i = 0; i < surfaces.getSurfaceCount(); i++ ) {
        addPart(start, surfaces.getSurface(i));
    }
}

DoomLineSideElevation *DoomLineSideElevation::ofLineSide(const DoomMap &map, const DoomMapMedia &media,
                                                         long lineSide)
{
    long i;
    long side;

    for ( i = 0; i < map.getLines().size(); i++ ) {
        const DoomLine &line = map.getLines().get(i);
        for ( side = 0; side < 2; side++ ) {
            if ( line.hasSide(side) && line.getSide(side) == lineSide ) {
                return new DoomLineSideElevation(map, media, i, side);
            }
        }
    }
    return NULL;
}

double DoomLineSideElevation::distance(const Vector2Di &start, double x, double y)
{
    return Math::sqrt((x - start.x()) * (x - start.x()) + (y - start.y()) * (y - start.y()));
}

void DoomLineSideElevation::addPart(const Vector2Di &start, const DoomSurface &quad)
{
    const Vector3Dd &low = quad.getVertices().get(0);
    const Vector3Dd &high = quad.getVertices().get(2);
    const double bottom = low.z() > floor ? low.z() : floor;
    const double top = high.z() < ceiling ? high.z() : ceiling;

    if ( top <= bottom ) {
        return;
    }
    // The row goes down one texel for each map unit
    const double rowAtTheFloorOfTheMap = quad.getTexels().get(0).y() + low.z();
    parts.add(DoomLineSideElevationPart(quad.getImage(), distance(start, low.x(), low.y()),
        distance(start, high.x(), high.y()), bottom, top, quad.getTexels().get(0).x(), quad.getTexels().get(2).x(),
        rowAtTheFloorOfTheMap - bottom, rowAtTheFloorOfTheMap - top, quad.isScrolling(), quad.getSidePart()));
}

long DoomLineSideElevation::getLineSide() const
{
    return lineSide;
}

double DoomLineSideElevation::getLength() const
{
    return length;
}

double DoomLineSideElevation::getFloor() const
{
    return floor;
}

double DoomLineSideElevation::getCeiling() const
{
    return ceiling;
}

double DoomLineSideElevation::getHeight() const
{
    return ceiling > floor ? ceiling - floor : 0.0;
}

const ArrayList<DoomLineSideElevationPart> &DoomLineSideElevation::getParts() const
{
    return parts;
}

const String &DoomLineSideElevation::getTextureName(long sidePart) const
{
    return textureNames[sidePart];
}

/**
C++ port note: no comparison nor operation with NaN, whose result Turbo C++
3.0 does not define
*/
double DoomLineSideElevation::getCenterOfSidePart(long sidePart) const
{
    long i;
    BOOLEAN seen = FALSE;
    double bottom = 0.0;
    double top = 0.0;

    for ( i = 0; i < parts.size(); i++ ) {
        const DoomLineSideElevationPart &part = parts.get(i);
        if ( part.getSidePart() == sidePart ) {
            bottom = !seen || part.getBottom() < bottom ? part.getBottom() : bottom;
            top = !seen || part.getTop() > top ? part.getTop() : top;
            seen = TRUE;
        }
    }
    return seen ? (bottom + top) / 2.0 : Double::NaN;
}
