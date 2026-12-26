#ifndef __SKETCHPAD_SOLID_BUILDER__
#define __SKETCHPAD_SOLID_BUILDER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidCheck.h"

class SketchpadModel;

/**
Makes solids in a 3D picture, as POINT3, LINE3, FACE3 and SOLID3 entities. The
points and lines are shared by the faces, and by the modules of a chair or a
house, so that moving a point changes everything that uses it.

The shapes stand on a horizontal base, and `base` is its middle. If a method
fails, the model can have entities of the solid that was not finished:
`SketchpadSolidCommands` leaves the drawing as it was.
*/
class SketchpadSolidBuilder {
  private:
    static int findPoint(const SketchpadModel &model, const java::ArrayList<int> &pointIds,
        const Vector3Dd &position);
    static SketchpadResult addModule(SketchpadModel &model, int pictureId, const java::ArrayList<Vector3Dd> &corners,
        const java::ArrayList<java::ArrayList<int> > &loops, java::ArrayList<int> &pointIds,
        java::ArrayList<int> &outSolidIds);
    static SketchpadResult addPrism(SketchpadModel &model, int pictureId, const java::ArrayList<Vector3Dd> &base,
        const Vector3Dd &sweep, java::ArrayList<int> &pointIds, java::ArrayList<int> &outSolidIds);
    static SketchpadResult addBox(SketchpadModel &model, int pictureId, const Vector3Dd &low, const Vector3Dd &high,
        java::ArrayList<int> &pointIds, java::ArrayList<int> &outSolidIds);
    static bool arePositive(double a, double b, double c);
    static SketchpadResult badSize();

  public:
    static const int MAXIMUM_SIDES = 128;

    // One convex module each; the result has the id of the SOLID3
    static SketchpadResult createBox(SketchpadModel &model, int pictureId, const Vector3Dd &base, double width,
        double depth, double height);
    /** Regular prism; its first side looks to -y */
    static SketchpadResult createPrism(SketchpadModel &model, int pictureId, const Vector3Dd &base, int sides,
        double radius, double height);
    /** Any flat simple polygon moved along a vector; not convex if the polygon is not */
    static SketchpadResult createPrism(SketchpadModel &model, int pictureId,
        const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &sweep);
    static SketchpadResult createPyramid(SketchpadModel &model, int pictureId, const Vector3Dd &base, int sides,
        double radius, double height);
    /** Half a box: its height is that of the side of +x, and 0 in the side of -x */
    static SketchpadResult createWedge(SketchpadModel &model, int pictureId, const Vector3Dd &base, double width,
        double depth, double height);

    // Several convex modules. The result has the id of the first one
    /** Seat, back (at +y) and four legs */
    static SketchpadResult createChair(SketchpadModel &model, int pictureId, const Vector3Dd &base, double width,
        double depth, double seatHeight, double height, java::ArrayList<int> &outSolidIds);
    /** Walls and a roof with its ridge along x */
    static SketchpadResult createHouse(SketchpadModel &model, int pictureId, const Vector3Dd &base, double width,
        double depth, double wallHeight, double height, java::ArrayList<int> &outSolidIds);

    // From what is drawn
    /**
    A flat face with a loop of points that exist, and the lines of its sides
    that do not exist yet.
    */
    static SketchpadResult createFace(SketchpadModel &model, int pictureId, const java::ArrayList<int> &pointIds,
        SketchpadSolidCheck &outCheck);
    /**
    A solid with a closed set of faces.
    @param correctOrientation true to turn the faces that look to the wrong
    side. A face that is part of other solid is not turned: a new one takes
    its place
    @param outCheck why it is not a solid
    */
    static SketchpadResult createSolid(SketchpadModel &model, int pictureId, const java::ArrayList<int> &faceIds,
        bool correctOrientation, SketchpadSolidCheck &outCheck);
    /** Validation of a SOLID3 that exists, as it is in the drawing */
    static SketchpadSolidCheck check(const SketchpadModel &model, int solidId, bool convexNeeded);
};

#endif
