#include "vsdk/toolkit/environment/acoustics/AcousticSpaceValidator.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_ConvexPolygon.h"

java::ArrayList<java::String>
AcousticSpaceValidator::validate(const AcousticSpace &space)
{
    java::ArrayList<java::String> problems;
    for ( int i = 0; i < space.getLinks().getLinkCount(); i++ ) {
        if ( space.getLinks().getLink(i).isOpen() ) {
            checkOpenLink(space, i, problems);
        }
        else {
            checkCoveredLink(space, i, problems);
        }
    }
    checkSides(space, problems);
    return problems;
}

bool
AcousticSpaceValidator::joins(const AcousticSpace &space, const BinarySpacePartitionLink &link, AcousticCellKind one,
    AcousticCellKind other)
{
    const AcousticCellKind front = space.getKind(link.getLeaf(0));
    const AcousticCellKind back = space.getKind(link.getLeaf(1));
    return (front == one && back == other) || (front == other && back == one);
}

void
AcousticSpaceValidator::checkOpenLink(const AcousticSpace &space, int index,
    java::ArrayList<java::String> &problems)
{
    const BinarySpacePartitionLink &link = space.getLinks().getLink(index);
    const bool isOpening = joins(space, link, AcousticCellKind::AIR, AcousticCellKind::OUTSIDE);
    const bool isMixed = !space.hasWholeWalls() &&
        joins(space, link, AcousticCellKind::WALL, AcousticCellKind::OUTSIDE);
    if ( space.getKind(link.getLeaf(0)) != space.getKind(link.getLeaf(1)) && !isOpening && !isMixed ) {
        problems.add(java::String::format("The open link %d joins the cells %d and %d, of different kinds",
            index, link.getLeaf(0), link.getLeaf(1)));
    }
}

void
AcousticSpaceValidator::checkCoveredLink(const AcousticSpace &space, int index,
    java::ArrayList<java::String> &problems)
{
    const BinarySpacePartitionLink &link = space.getLinks().getLink(index);
    const Vector3Dd front = _ConvexPolygon::areaVectorOf(link.getCorners());
    for ( int i = 0; i < link.getPolygons().size(); i++ ) {
        const int polygon = link.getPolygons().get(i);
        const Vector3Dd toAir = _ConvexPolygon::areaVectorOf(space.getPolygon(polygon).getCorners());
        const int behind = link.getLeaf(toAir.dotProduct(front) > 0 ? 1 : 0);
        const bool isOutside = !space.hasWholeWalls() && space.getKind(behind) == AcousticCellKind::OUTSIDE;
        if ( !space.isSolid(behind) && !isOutside ) {
            problems.add(java::String::format("The cell %d is behind the polygon %d, and is not solid",
                behind, polygon));
        }
    }
}

void
AcousticSpaceValidator::checkSides(const AcousticSpace &space, java::ArrayList<java::String> &problems)
{
    for ( int i = 0; i < space.getCellCount(); i++ ) {
        const BinarySpacePartitionCell cell = space.getSubdivision().makeCell(i);
        bool isAtSide = false;
        for ( int j = 0; j < cell.getWallCount(); j++ ) {
            isAtSide = isAtSide || cell.getWallPlaneIndex(j) == BinarySpacePartitionCell::NO_PLANE;
        }
        const bool isWall = !space.hasWholeWalls() && space.getKind(i) == AcousticCellKind::WALL;
        if ( isAtSide && space.getKind(i) != AcousticCellKind::OUTSIDE && !isWall ) {
            problems.add(java::String::format(
                "The cell %d is at a side of the domain, and not out of the building", i));
        }
    }
}
