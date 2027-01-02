#ifndef __SOLID_SKIN__
#define __SOLID_SKIN__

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
    static constexpr int UNCLAIMED = -1;

  private:
    double tolerance;
    java::ArrayList<SolidSkinFace> faces;

    /**
    @param tolerance two points at less than this distance are the same one
    */
    explicit SolidSkin(double tolerance): tolerance(tolerance) {}

    static java::ArrayList<SolidSurfaceClaim> sortByOrder(const java::ArrayList<SolidSurfaceClaim> &claims);
    SolidSkinFace divideFace(const _PolyhedralBoundedSolidFace &face,
        const java::ArrayList<SolidSurfaceClaim> &claims) const;
    java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> divideParts(
        const java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> &parts,
        const java::ArrayList<java::ArrayList<Vector2Dd>> &window, int slot,
        java::ArrayList<SolidSkinRegion> &regions) const;
    void addRegions(int slot, const java::ArrayList<java::ArrayList<Vector2Dd>> &contours,
        java::ArrayList<SolidSkinRegion> &regions) const;
    static java::ArrayList<Vector3Dd> pointsOf(const _PolyhedralBoundedSolidLoop &loop);
    static java::ArrayList<java::ArrayList<Vector2Dd>> project(const SolidSkinPlane &plane,
        const java::ArrayList<java::ArrayList<Vector3Dd>> &loops);

  public:
    /**
    @param tolerance two points at less than this distance are the same one
    @throws ArithmeticException if a face cannot be divided
    */
    SolidSkin(PolyhedralBoundedSolid &solid, const java::ArrayList<SolidSurfaceClaim> &claims,
        double tolerance);

    /**
    @param groupOfSlot for each slot, the number of the group where it goes
    @return a skin whose slots are the groups: the regions of one group that
    touch in a face are only one
    */
    SolidSkin grouped(const java::ArrayList<int> &groupOfSlot) const;
    /**
    @return in the order of the solid
    */
    const java::ArrayList<SolidSkinFace> &getFaces() const { return faces; }
    double getTolerance() const { return tolerance; }
};

#endif
