#ifndef __SOLID_SKIN__
#define __SOLID_SKIN__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSurfaceClaim.h"

class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidLoop;

/**
The division of the surface of a solid among the slots that claim it. The
solid is only shape: a face of it can have parts of several slots, as the
booleans join the faces of one plane, and its id changes with each boolean.
The skin does not change the solid nor keep it, and is made again with it.
*/
class SolidSkin {
  public:
    /** Slot of what no claim covers */
    enum { UNCLAIMED = -1 };

  private:
    double tolerance;
    ArrayList<SolidSkinFace> faces;

    /**
    @param tolerance two points at less than this distance are the same one
    */
    explicit SolidSkin(double tolerance): tolerance(tolerance) {}

    static ArrayList<SolidSurfaceClaim> sortByOrder(const ArrayList<SolidSurfaceClaim> &claims);
    SolidSkinFace divideFace(const _PolyhedralBoundedSolidFace &face,
        const ArrayList<SolidSurfaceClaim> &claims) const;
    ArrayList<ArrayList<ArrayList<Vector2Dd> > > divideParts(
        const ArrayList<ArrayList<ArrayList<Vector2Dd> > > &parts,
        const ArrayList<ArrayList<Vector2Dd> > &window, int slot,
        ArrayList<SolidSkinRegion> &regions) const;
    void addRegions(int slot, const ArrayList<ArrayList<Vector2Dd> > &contours,
        ArrayList<SolidSkinRegion> &regions) const;
    static ArrayList<Vector3Dd> pointsOf(const _PolyhedralBoundedSolidLoop &loop);
    static ArrayList<ArrayList<Vector2Dd> > project(const SolidSkinPlane &plane,
        const ArrayList<ArrayList<Vector3Dd> > &loops);

  public:
    /**
    @param tolerance two points at less than this distance are the same one
    @throws ArithmeticException if a face cannot be divided
    */
    SolidSkin(PolyhedralBoundedSolid &solid, const ArrayList<SolidSurfaceClaim> &claims,
        double tolerance);

    /**
    @param groupOfSlot for each slot, the number of the group where it goes
    @return a skin whose slots are the groups: the regions of one group that
    touch in a face are only one
    */
    SolidSkin grouped(const ArrayList<int> &groupOfSlot) const;
    /**
    @return in the order of the solid
    */
    const ArrayList<SolidSkinFace> &getFaces() const { return faces; }
    double getTolerance() const { return tolerance; }
};

#endif
