#ifndef __SKETCHPAD_VIEW_3__
#define __SKETCHPAD_VIEW_3__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
One of the four views of a drawing in space (JOHNSON_1963): top `(x, y)`,
front `(x, z)`, side `(y, z)` and perspective. It gives view coordinates,
where the square of the view is -1..1; its place in the scope is not known
here.
*/
class SketchpadView3 {
  public:
    enum Kind { TOP = 0, FRONT, SIDE, PERSPECTIVE, COUNT };

  private:
    Kind kind;
    // Orthographic views: middle of the view in its two coordinates, and
    // units of the space from there to its side
    double centerU;
    double centerV;
    double halfSize;
    // Perspective: a point that is looked at, the direction from it to the
    // eye (radians), and how far the eye is
    Vector3Dd target;
    double azimuth;
    double elevation;
    double distance;
    // Half size of the view over the distance to the eye: the convergence
    double halfAperture;

  public:
    explicit SketchpadView3(Kind inKind = TOP);

    Kind getKind() const { return kind; }
    const char *getName() const;
    bool isPerspective() const { return kind == PERSPECTIVE; }

    double getCenterU() const { return centerU; }
    double getCenterV() const { return centerV; }
    void setCenter(double u, double v) { centerU = u; centerV = v; }
    double getHalfSize() const { return halfSize; }
    void setHalfSize(double value) { halfSize = value; }
    const Vector3Dd &getTarget() const { return target; }
    void setTarget(const Vector3Dd &value) { target = value; }
    double getAzimuth() const { return azimuth; }
    double getElevation() const { return elevation; }
    void setOrientation(double inAzimuth, double inElevation) { azimuth = inAzimuth; elevation = inElevation; }
    double getDistance() const { return distance; }
    void setDistance(double value) { distance = value; }
    double getHalfAperture() const { return halfAperture; }
    void setHalfAperture(double value) { halfAperture = value; }

    /** Unit vectors of the view: to its right, up, and from the drawing to the eye */
    void getAxes(Vector3Dd &outRight, Vector3Dd &outUp, Vector3Dd &outToEye) const;
    /** @return the eye of the perspective */
    Vector3Dd getEye() const;
    /**
    @param outDepth grows with the distance from the eye
    @return false if the point is not in front of the eye
    */
    bool project(const Vector3Dd &point, double &outU, double &outV, double &outDepth) const;
    /**
    The points that are seen at a place of the view: `origin + t direction`
    @param outDirection unitary, away from the eye
    */
    void getRay(double u, double v, Vector3Dd &outOrigin, Vector3Dd &outDirection) const;
    /** @return the point that `project` sends to that place and depth */
    Vector3Dd unproject(double u, double v, double depth) const;

    // A depth that is linear over the image of a straight line, and grows
    // with the real one
    double toImageDepth(double depth) const { return isPerspective() ? -1.0 / depth : depth; }
    double fromImageDepth(double imageDepth) const { return isPerspective() ? -1.0 / imageDepth : imageDepth; }

    /** Points nearer to the eye than this, over its distance, are not seen */
    static constexpr double NEAR_LIMIT = 0.01;
};

#endif
