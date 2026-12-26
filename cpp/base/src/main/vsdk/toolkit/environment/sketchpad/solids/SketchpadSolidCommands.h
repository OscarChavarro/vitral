#ifndef __SKETCHPAD_SOLID_COMMANDS__
#define __SKETCHPAD_SOLID_COMMANDS__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidCheck.h"

class PolyhedralBoundedSolid;
class SketchpadDocument;
class SketchpadModel;

/**
The commands of the solids, on the current picture of a document: a
three-dimensional one, and not in the historical mode. As the other commands,
each one is done completely, or the drawing does not change, and is one step
for `undo`. See `SketchpadSolidBuilder` for the shapes.
*/
class SketchpadSolidCommands {
  private:
    static SketchpadResult begin(SketchpadDocument &document);
    static void removeSolid(SketchpadModel &model, int solidId);
    static SketchpadResult end(SketchpadDocument &document, const SketchpadResult &result);

  public:
    static SketchpadResult createBox(SketchpadDocument &document, const Vector3Dd &base, double width, double depth,
        double height);
    static SketchpadResult createPrism(SketchpadDocument &document, const Vector3Dd &base, int sides, double radius,
        double height);
    static SketchpadResult createPyramid(SketchpadDocument &document, const Vector3Dd &base, int sides,
        double radius, double height);
    static SketchpadResult createWedge(SketchpadDocument &document, const Vector3Dd &base, double width,
        double depth, double height);
    static SketchpadResult createChair(SketchpadDocument &document, const Vector3Dd &base, double width,
        double depth, double seatHeight, double height, java::ArrayList<int> &outSolidIds);
    static SketchpadResult createHouse(SketchpadDocument &document, const Vector3Dd &base, double width,
        double depth, double wallHeight, double height, java::ArrayList<int> &outSolidIds);
    static SketchpadResult createFace(SketchpadDocument &document, const java::ArrayList<int> &pointIds,
        SketchpadSolidCheck &outCheck);
    static SketchpadResult createSolid(SketchpadDocument &document, const java::ArrayList<int> &faceIds,
        bool correctOrientation, SketchpadSolidCheck &outCheck);
    /**
    Puts a solid of the modeler of Vitral in the picture, as an external
    module. Only in the `vitral` mode.
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static SketchpadResult importSolid(SketchpadDocument &document, PolyhedralBoundedSolid *solidRef);

    /**
    Changes two solids into the result of an operation of the modeler of
    Vitral. Only in the `vitral` mode.
    @param operation of `PolyhedralBoundedSolidModeler`: UNION,
    INTERSECTION or SUBTRACT (the second one is taken out of the first)
    */
    static SketchpadResult combine(SketchpadDocument &document, int solidId, int otherSolidId, int operation);

    /**
    Says if solids of the drawing are right. It changes nothing.
    @param solidId a SOLID3, or 0 for all those of the current picture
    @param convexNeeded true to know if they are modules for Roberts' method
    @param outChecks one for each solid
    */
    static SketchpadResult check(const SketchpadDocument &document, int solidId, bool convexNeeded,
        java::ArrayList<SketchpadSolidCheck> &outChecks);
};

#endif
