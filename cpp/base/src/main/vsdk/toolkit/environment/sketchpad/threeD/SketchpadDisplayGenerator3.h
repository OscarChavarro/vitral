#ifndef __SKETCHPAD_DISPLAY_GENERATOR_3__
#define __SKETCHPAD_DISPLAY_GENERATOR_3__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadTransform3D.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayOptions.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadStrokeBuilder.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadViewSet3.h"

class SketchpadEntity;
class SketchpadModel;
class SketchpadVisibility3;

/**
Makes the display file of a picture in space: the same drawing in each one of
its views, with the instances expanded. The tags are those of the flat
pictures, and also the view and the depth.
*/
class SketchpadDisplayGenerator3 {
  private:
    const SketchpadModel &model;
    const SketchpadViewSet3 &viewSet;
    const SketchpadDisplayOptions &options;
    const java::ArrayList<int> &moving;
    /// BORROW: of the caller, valid while this object is, or null; never deleted here.
    SketchpadVisibility3 *visibilityRef;
    SketchpadDisplayFile &file;
    SketchpadStrokeBuilder builder;
    java::ArrayList<int> pictureStack;
    // Of the view in course
    int kind;
    double centerX;
    double centerY;
    double half;
    bool linesAreClassified;
    java::ArrayList<double> glyphCenters;

    bool toScope(const Vector3Dd &point, double &outX, double &outY, double &outDepth) const;
    bool isInView(double x, double y) const;
    void addLine(const Vector3Dd &start, const Vector3Dd &end);
    void addBox(const Vector3Dd &minimum, const Vector3Dd &maximum, const SketchpadTransform3D &transform);
    bool isMoving(const SketchpadEntity &entity) const;
    bool isHidden(const SketchpadEntity &entity) const;
    double tagEntity(const SketchpadEntity &entity, int pathNode, double intensity, bool entityMoving);
    int findPathNode(const java::ArrayList<int> &path);

    void drawView(int pictureId);
    void drawSegments(int pictureId);
    void drawPicture(int pictureId, const SketchpadTransform3D &transform, int pathNode, bool pictureMoving,
        double intensity);
    void drawInstance(const SketchpadEntity &instance, const SketchpadTransform3D &transform, int pathNode,
        bool instanceMoving, double intensity);
    void drawFace(const SketchpadEntity &face, const SketchpadTransform3D &transform);
    void drawPoint(const SketchpadEntity &point, const SketchpadTransform3D &transform, int pathNode,
        bool pointMoving);
    void drawNumber(const SketchpadEntity &scalar, double intensity);
    void drawConstraint(const SketchpadEntity &constraint);

  public:
    /// BORROW: `inVisibilityRef`: see `visibilityRef`.
    SketchpadDisplayGenerator3(const SketchpadModel &inModel, const SketchpadViewSet3 &inViewSet,
        const SketchpadDisplayOptions &inOptions, const java::ArrayList<int> &inMoving,
        SketchpadVisibility3 *inVisibilityRef, SketchpadDisplayFile &outFile);

    void generate(int pictureId);

    /**
    @return where an entity is, for the arms of the constraints; a number is
    in the middle of what it measures
    @return false if it is nowhere
    */
    static bool findAnchor(const SketchpadModel &model, int id, Vector3Dd &outPosition);
};

#endif
