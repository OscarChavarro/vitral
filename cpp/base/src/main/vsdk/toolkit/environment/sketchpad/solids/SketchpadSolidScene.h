#ifndef __SKETCHPAD_SOLID_SCENE__
#define __SKETCHPAD_SOLID_SCENE__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadPolyhedron.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidCheck.h"

class SketchpadModel;
class SketchpadTransform3D;

/**
The solids of a picture, with those of its instances, as they are now in the
drawing. It is a copy: other thread can work on it while the drawing changes.

A set of faces that is no longer a solid (a face that lost its flatness when a
point was moved, for example) is not in the scene but in its problems, so that
it can be shown as wires. The faces of the scene always look to the outside,
also when those of the drawing do not.
*/
class SketchpadSolidScene {
  private:
    java::ArrayList<SketchpadPolyhedron> solids;
    java::ArrayList<SketchpadSolidCheck> problems;

    void expand(const SketchpadModel &model, int pictureId, const SketchpadTransform3D &transform, int instanceId,
        java::ArrayList<int> &path, java::ArrayList<int> &instancePath, int &placementCount);
    void addSolid(const SketchpadModel &model, int solidId, const SketchpadTransform3D &transform, int instanceId,
        int placement);

  public:
    SketchpadSolidScene() {}
    void clear();
    /** All the solids that are seen in a 3D picture, with its instances expanded */
    void addPicture(const SketchpadModel &model, int pictureId);
    void addSolids(const SketchpadModel &model, const java::ArrayList<int> &solidIds);

    const java::ArrayList<SketchpadPolyhedron> &getSolids() const { return solids; }
    java::ArrayList<SketchpadPolyhedron> &getSolids() { return solids; }
    const java::ArrayList<SketchpadSolidCheck> &getProblems() const { return problems; }

    /**
    Takes a SOLID3 out of the drawing, without validating it.
    @return a check that fails only if something is not a face or a point
    */
    static SketchpadSolidCheck read(const SketchpadModel &model, int solidId, const SketchpadTransform3D &transform,
        SketchpadPolyhedron &outSolid);
    /** As `read`, for faces that are not a solid yet */
    static SketchpadSolidCheck readFaces(const SketchpadModel &model, const java::ArrayList<int> &faceIds,
        const SketchpadTransform3D &transform, SketchpadPolyhedron &outSolid);
    /** @return the LINE3 between two points, or 0 */
    static int findLine(const SketchpadModel &model, int pointId, int otherPointId);
};

#endif
