#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"

const double DoomMapWallPicker::REACH = 1.0e6;
const double DoomMapWallPicker::ROUNDING = 1.0;

DoomMapWallPicker::DoomMapWallPicker(const DoomMap& inMap,
                                     const DoomMapMedia& inMedia)
    : map(inMap), media(inMedia), sector(NONE), leaf(NONE),
      lineSegment(NONE)
{
}

long DoomMapWallPicker::pick(Camera* cameraRef, double x, double y)
{
    cameraRef->updateVectors();
    const CameraRaySampler sampler(*cameraRef);
    return pickAlong(sampler.generateRay(x, y));
}

long DoomMapWallPicker::pickAlong(const Ray& ray)
{
    long root;
    long found;

    sector = NONE;
    leaf = NONE;
    lineSegment = NONE;
    if ( map.getLeaves().size() == 0 ) {
        return NONE;
    }
    // A map with a single leaf has no nodes
    root = DoomBspNode::LEAF_FLAG;
    if ( map.getNodes().size() > 0 ) {
        root = (long)map.getNodes().size() - 1;
    }
    found = walk(root, ray, 0.0, REACH);
    return found == NOTHING_YET ? (long)NONE : found;
}

long DoomMapWallPicker::pickSector(Camera* cameraRef, double x, double y)
{
    cameraRef->updateVectors();
    const CameraRaySampler sampler(*cameraRef);
    return pickSectorAlong(sampler.generateRay(x, y));
}

long DoomMapWallPicker::pickSectorAlong(const Ray& ray)
{
    pickAlong(ray);
    return sector;
}

long DoomMapWallPicker::pickLeaf(Camera* cameraRef, double x, double y)
{
    cameraRef->updateVectors();
    const CameraRaySampler sampler(*cameraRef);
    return pickLeafAlong(sampler.generateRay(x, y));
}

long DoomMapWallPicker::pickLeafAlong(const Ray& ray)
{
    pickAlong(ray);
    return leaf;
}

long DoomMapWallPicker::pickLineSegment(Camera* cameraRef, double x, double y)
{
    cameraRef->updateVectors();
    const CameraRaySampler sampler(*cameraRef);
    return pickLineSegmentAlong(sampler.generateRay(x, y));
}

long DoomMapWallPicker::pickLineSegmentAlong(const Ray& ray)
{
    pickAlong(ray);
    return lineSegment;
}

long DoomMapWallPicker::walk(long child, const Ray& ray, double from,
                             double to)
{
    long found;

    if ( DoomBspNode::isLeaf(child) ) {
        return walkLeaf(DoomBspNode::indexOf(child), ray, from, to);
    }
    const DoomBspNode& node = map.getNodes().get(child);
    const Vector2Di& direction = node.getPartitionDirection();
    const double atStart =
        crossFrom(node.getPartitionOrigin(), direction, ray);
    const double perUnit = crossAlong(direction, ray);
    const double crossing = perUnit == 0.0 ? to : -atStart / perUnit;
    const BOOLEAN isCrossed = crossing > from && crossing < to;
    const double middle = (from + (isCrossed ? crossing : to)) / 2.0;
    // The right side (0) is where the cross product is negative
    const long nearest = atStart + middle * perUnit < 0.0 ? 0 : 1;
    if ( !isCrossed ) {
        return walk(node.getChild(nearest), ray, from, to);
    }
    found = walk(node.getChild(nearest), ray, from, crossing);
    if ( found != NOTHING_YET ) {
        return found;
    }
    return walk(node.getChild(nearest ^ 1), ray, crossing, to);
}

long DoomMapWallPicker::walkLeaf(long leafIndex, const Ray& ray, double from,
                                 double to)
{
    long i;
    long found = NOTHING_YET;
    long seen = NONE;
    long wall = NONE;
    const DoomBspLeaf& leaf = map.getLeaves().get(leafIndex);
    double nearest = flatAlong(leafIndex, ray, from, to);

    if ( nearest <= to ) {
        found = NONE;
        seen = map.getLeafSector(leafIndex);
    }
    for ( i = 0; i < leaf.getLineSegmentCount(); i++ ) {
        const long segIndex = leaf.getFirstLineSegment() + i;
        const DoomBspLineSegment& seg = map.getLineSegments().get(segIndex);
        const Vector2Di& start = map.getVertices().get(seg.getStartVertex());
        const Vector2Di direction =
            map.getVertices().get(seg.getEndVertex()).subtract(start);
        const double perUnit = crossAlong(direction, ray);
        if ( perUnit == 0.0 ) {
            continue;
        }
        // Also from its back, as it is drawn: such walls are seen over the ceilings of the sky
        const double crossing = -crossFrom(start, direction, ray) / perUnit;
        if ( crossing < 0.0 || crossing < from - ROUNDING ||
             crossing > to + ROUNDING || crossing >= nearest ) {
            continue;
        }
        if ( hasWallAt(segIndex, ray.getOrigin().add(
                 ray.getDirection().multiply(crossing))) ) {
            nearest = crossing;
            found = map.getLines().get(seg.getLine()).getSide(seg.getSide());
            seen = map.getLineSegmentFrontSector(segIndex);
            wall = segIndex;
        }
    }
    if ( found != NOTHING_YET ) {
        sector = seen;
        this->leaf = leafIndex;
        lineSegment = wall;
    }
    return found;
}

double DoomMapWallPicker::flatAlong(long leafIndex, const Ray& ray,
                                    double from, double to) const
{
    long i;
    const double none = REACH * 2.0;
    const long sectorIndex = map.getLeafSector(leafIndex);
    const double rise = ray.getDirection().z();

    if ( sectorIndex == DoomMap::NO_SECTOR || rise == 0.0 ) {
        return none;
    }
    const DoomSector& sector = map.getSectors().get(sectorIndex);
    const String& flat =
        rise < 0.0 ? sector.getFloorFlat() : sector.getCeilingFlat();
    const long height =
        rise < 0.0 ? sector.getFloorHeight() : sector.getCeilingHeight();
    const double distance = (height - ray.getOrigin().z()) / rise;
    if ( flat.equalsIgnoreCase(map.getSkyBackground().getFlat()) ||
         distance < 0.0 || distance < from || distance > to ) {
        return none;
    }
    // The leaf is at the right side of all its segs
    const DoomBspLeaf& leaf = map.getLeaves().get(leafIndex);
    for ( i = 0; i < leaf.getLineSegmentCount(); i++ ) {
        const DoomBspLineSegment& seg =
            map.getLineSegments().get(leaf.getFirstLineSegment() + i);
        const Vector2Di& start = map.getVertices().get(seg.getStartVertex());
        const Vector2Di direction =
            map.getVertices().get(seg.getEndVertex()).subtract(start);
        if ( crossFrom(start, direction, ray) +
             distance * crossAlong(direction, ray) > 0.0 ) {
            return none;
        }
    }
    return distance;
}

BOOLEAN DoomMapWallPicker::hasWallAt(long segIndex,
                                     const Vector3Dd& point) const
{
    long i;
    const DoomMapSurfaces wall =
        DoomMapSurfaces::ofLineSegment(map, media, segIndex);

    for ( i = 0; i < wall.getSurfaceCount(); i++ ) {
        if ( isInside(wall.getSurface(i), point) ) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN DoomMapWallPicker::isInside(const DoomSurface& wall,
                                    const Vector3Dd& point)
{
    const ArrayList<Vector3Dd>& corners = wall.getVertices();
    const Vector3Dd along = corners.get(1).subtract(corners.get(0));
    const double projected =
        point.subtract(corners.get(0)).dotProduct(along);

    return projected >= 0.0 && projected <= along.dotProduct(along) &&
        point.z() >= corners.get(0).z() && point.z() <= corners.get(2).z();
}

double DoomMapWallPicker::crossFrom(const Vector2Di& start,
                                    const Vector2Di& direction,
                                    const Ray& ray)
{
    return direction.x() * (ray.getOrigin().y() - start.y()) -
        direction.y() * (ray.getOrigin().x() - start.x());
}

double DoomMapWallPicker::crossAlong(const Vector2Di& direction,
                                     const Ray& ray)
{
    return direction.x() * ray.getDirection().y() -
        direction.y() * ray.getDirection().x();
}
