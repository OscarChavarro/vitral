#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkin.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_PlanarContours.h"

// The lowest order goes first
class SolidSurfaceClaimOrder: public Comparator<SolidSurfaceClaim> {
  public:
    virtual int compare(const SolidSurfaceClaim &first, const SolidSurfaceClaim &second) const
    {
        return first.getOrder() < second.getOrder() ? -1 : (first.getOrder() > second.getOrder() ? 1 : 0);
    }
};

SolidSkin::SolidSkin(PolyhedralBoundedSolid &solid, const ArrayList<SolidSurfaceClaim> &claims,
    double tolerance): tolerance(tolerance)
{
    const ArrayList<SolidSurfaceClaim> ordered = sortByOrder(claims);
    for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
        faces.add(divideFace(*solid.getPolygonsList().get(i), ordered));
    }
}

SolidSkin
SolidSkin::grouped(const ArrayList<int> &groupOfSlot) const
{
    SolidSkin result(tolerance);
    for ( long i = 0; i < faces.size(); i++ ) {
        const SolidSkinFace &face = faces.get(i);
        ArrayList<int> groups;
        ArrayList<ArrayList<ArrayList<Vector2Dd> > > unions;
        for ( long j = 0; j < face.getRegions().size(); j++ ) {
            const SolidSkinRegion &region = face.getRegions().get(j);
            const int group = region.getSlot() == UNCLAIMED ? UNCLAIMED : groupOfSlot.get(region.getSlot());
            const long place = groups.indexOf(group);
            if ( place < 0 ) {
                groups.add(group);
                unions.add(region.getContours());
            }
            else {
                unions.set(place, _PlanarContours::unite(unions.get(place), region.getContours(), tolerance));
            }
        }
        ArrayList<SolidSkinRegion> regions;
        for ( long k = 0; k < groups.size(); k++ ) {
            addRegions(groups.get(k), unions.get(k), regions);
        }
        result.faces.add(SolidSkinFace(face.getId(), face.getPlane(), face.getContours(), regions));
    }
    return result;
}

/**
Stable: with the same order, the first claim goes first
*/
ArrayList<SolidSurfaceClaim>
SolidSkin::sortByOrder(const ArrayList<SolidSurfaceClaim> &claims)
{
    ArrayList<SolidSurfaceClaim> ordered = claims;
    ordered.sort(SolidSurfaceClaimOrder());
    return ordered;
}

SolidSkinFace
SolidSkin::divideFace(const _PolyhedralBoundedSolidFace &face, const ArrayList<SolidSurfaceClaim> &claims) const
{
    ArrayList<ArrayList<Vector3Dd> > loops;
    for ( int i = 0; i < face.getBoundariesList().size(); i++ ) {
        loops.add(pointsOf(*face.getBoundariesList().get(i)));
    }
    const SolidSkinPlane plane(SolidSkinPlane::normalOfLoops(loops), loops.get(0).get(0));
    const ArrayList<ArrayList<Vector2Dd> > contours = project(plane, loops);
    ArrayList<SolidSkinRegion> regions;

    // The parts that no claim has taken yet. Each claim divides only the ones
    // near it, which soon have few corners
    ArrayList<ArrayList<ArrayList<Vector2Dd> > > rest;
    rest.add(contours);
    for ( long k = 0; k < claims.size() && !rest.isEmpty(); k++ ) {
        const SolidSurfaceClaim &claim = claims.get(k);
        if ( plane.hasPolygon(claim.getContours().get(0), claim.getNormal(), tolerance) ) {
            rest = divideParts(rest, project(plane, claim.getContours()), claim.getSlot(), regions);
        }
    }
    for ( long m = 0; m < rest.size(); m++ ) {
        regions.add(SolidSkinRegion(UNCLAIMED, rest.get(m)));
    }
    return SolidSkinFace(face.getId(), plane, contours, regions);
}

/**
@param regions receives what is in the window
@return what is out of it
*/
ArrayList<ArrayList<ArrayList<Vector2Dd> > >
SolidSkin::divideParts(const ArrayList<ArrayList<ArrayList<Vector2Dd> > > &parts,
    const ArrayList<ArrayList<Vector2Dd> > &window, int slot,
    ArrayList<SolidSkinRegion> &regions) const
{
    ArrayList<ArrayList<ArrayList<Vector2Dd> > > rest;
    double bounds[4];
    _PlanarContours::boundsOf(window, bounds);
    for ( long i = 0; i < parts.size(); i++ ) {
        double partBounds[4];
        _PlanarContours::boundsOf(parts.get(i), partBounds);
        if ( _PlanarContours::areApart(bounds, partBounds, -tolerance) ) {
            rest.add(parts.get(i));
            continue;
        }
        ArrayList<ArrayList<Vector2Dd> > inner;
        ArrayList<ArrayList<Vector2Dd> > outer;
        _PlanarContours::divide(window, parts.get(i), tolerance, inner, outer);
        addRegions(slot, inner, regions);
        rest.addAll(_PlanarContours::separate(outer, tolerance));
    }
    return rest;
}

void
SolidSkin::addRegions(int slot, const ArrayList<ArrayList<Vector2Dd> > &contours,
    ArrayList<SolidSkinRegion> &regions) const
{
    const ArrayList<ArrayList<ArrayList<Vector2Dd> > > parts =
        _PlanarContours::separate(contours, tolerance);
    for ( long i = 0; i < parts.size(); i++ ) {
        regions.add(SolidSkinRegion(slot, parts.get(i)));
    }
}

ArrayList<Vector3Dd>
SolidSkin::pointsOf(const _PolyhedralBoundedSolidLoop &loop)
{
    ArrayList<Vector3Dd> points;
    for ( int i = 0; i < loop.getHalfEdgesList().size(); i++ ) {
        points.add(loop.getHalfEdgesList().get(i)->getStartingVertex()->getPosition());
    }
    return points;
}

ArrayList<ArrayList<Vector2Dd> >
SolidSkin::project(const SolidSkinPlane &plane, const ArrayList<ArrayList<Vector3Dd> > &loops)
{
    ArrayList<ArrayList<Vector2Dd> > contours;
    for ( long i = 0; i < loops.size(); i++ ) {
        ArrayList<Vector2Dd> contour;
        for ( long j = 0; j < loops.get(i).size(); j++ ) {
            contour.add(plane.project(loops.get(i).get(j)));
        }
        contours.add(contour);
    }
    return contours;
}
