#ifndef __SKETCHPAD_SOLID_CONVERTER__
#define __SKETCHPAD_SOLID_CONVERTER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"

class PolyhedralBoundedSolid;
class SketchpadModel;

/**
From the solids of a drawing to those of the modeler of Vitral, and back.
*/
class SketchpadSolidConverter {
  public:
    /**
    @param positions places of the points
    @param faces for each face, the indexes of its points, counterclockwise
    from outside. The id of each vertex of the result is the index of its
    position plus one
    @param outProblem why there is no result
    */
    /// OWN (return): new solid, or null if it can not be made; the caller deletes it.
    static PolyhedralBoundedSolid *toBoundedSolid(const java::ArrayList<Vector3Dd> &positions,
        const java::ArrayList<java::ArrayList<int> > &faces, java::String &outProblem);

    /**
    Puts a solid of the modeler (also the result of a boolean operation) in a
    3D picture. All its entities are marked as external. A face with holes is
    divided in triangles that share its plane, because a FACE3 has only one
    loop; the edges between them have no LINE3 and are not drawn.
    @param solidRef it does not change
    @return the id of the SOLID3
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static SketchpadResult importBoundedSolid(SketchpadModel &model, int pictureId,
        PolyhedralBoundedSolid *solidRef);
};

#endif
