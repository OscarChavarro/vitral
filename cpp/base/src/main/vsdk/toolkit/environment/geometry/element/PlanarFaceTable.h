#ifndef __PLANAR_FACE_TABLE__
#define __PLANAR_FACE_TABLE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceParametrization.h"

/**
What the ray test of a `PlanarFace` reads, for many faces, in one contiguous
table of numbers: the plane and the vertices projected along the dominant
axis. `rangeHit` gives the answers of `PlanarFace::rayHit`, bit for bit, for
consecutive faces and without visiting the face objects.

Filled with `addFace`, closed with `close`, and then only read, by any number of threads. It has no
pointers, so it can be copied as it is to a buffer of a compute shader.
*/
class PlanarFaceTable {
  public:
    // Values per face: normal, plane constant and four projected vertices
    static const int STRIDE = 12;

  private:
    static const int PLANE_VALUES = 4;

    // Kinds of face, the tag of the switch of `rangeHit`
    static const int TRIANGLE_YZ = 0;
    static const int TRIANGLE_XZ = 1;
    static const int TRIANGLE_XY = 2;
    static const int QUADRILATERAL_YZ = 3;
    static const int QUADRILATERAL_XZ = 4;
    static const int QUADRILATERAL_XY = 5;

    java::ArrayList<double> values;
    java::ArrayList<int> kinds;
    java::ArrayList<int> runEnds; // Of the run of faces of the same kind that contains each face

    /// BORROW: `valueRef`, `hitRef`: valid during the call; never deleted here.
    template <int KIND>
    static bool faceHit(const double *valueRef, const Vector3Dd &origin, const Vector3Dd &direction, bool acceptFront,
        bool acceptBack, double minimumDistance, double maximumDistance, PlanarFace::RayHit *hitRef);
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    template <int KIND, class Filter>
    int runHit(int first, int end, const Vector3Dd &origin, const Vector3Dd &direction, bool acceptFront,
        bool acceptBack, double minimumDistance, double &inOutBestDistance, bool anyHit, const Filter &filter,
        PlanarFace::RayHit *hitRef) const;

  public:
    PlanarFaceTable();

    /** @return the index of the face in the table */
    int addFace(const PlanarFace &face);
    /** Call it after the last face: finds the runs */
    void close();
    int getNumberOfFaces() const { return (int)kinds.size(); }
    /** @param index 0 to STRIDE - 1: normal, plane constant and four projected
    vertices (two values each) */
    double getValue(const int face, const int index) const { return values.get((long int)STRIDE * face + index); }
    /** @return 0 to 2 for a triangle, 3 to 5 for a quadrilateral: the dominant
    axis (x, y, z) in each case */
    int getKind(const int face) const { return kinds.get(face); }

    /**
    Tests the faces [first, first + count) in this order: two levels of
    dispatch, one switch per run of faces of the same kind and then a loop
    without branches on the kind. The interval shrinks with every hit, so of
    several at the same distance the last one is taken.
    @param filter `bool operator()(int face)`: whether a face that is hit counts
    @param anyHit ends at the first hit
    @return the face of the accepted hit, or -1; `hitRef` is only written with one
    */
    /// BORROW: `hitRef`: output record of the caller, may be null; only written during the call.
    template <class Filter>
    int rangeHit(int first, int count, const Vector3Dd &origin, const Vector3Dd &direction, bool acceptFront,
        bool acceptBack, double minimumDistance, double &inOutBestDistance, bool anyHit, const Filter &filter,
        PlanarFace::RayHit *hitRef) const;
};

template <int KIND>
inline bool
PlanarFaceTable::faceHit(const double *valueRef, const Vector3Dd &origin, const Vector3Dd &direction,
    const bool acceptFront, const bool acceptBack, const double minimumDistance, const double maximumDistance,
    PlanarFace::RayHit *hitRef)
{
    const double normalDotDirection = valueRef[0] * direction.x() + valueRef[1] * direction.y() + valueRef[2] * direction.z();
    const bool back = normalDotDirection > PlanarFaceParametrization::EPSILON;
    const bool front = normalDotDirection < -PlanarFaceParametrization::EPSILON;
    if ( !((back && acceptBack) || (front && acceptFront)) ) {
        return false;
    }
    const double distance =
        -(valueRef[0] * origin.x() + valueRef[1] * origin.y() + valueRef[2] * origin.z() + valueRef[3]) / normalDotDirection;
    if ( distance > maximumDistance || distance < minimumDistance ) {
        return false;
    }
    const double x = origin.x() + distance * direction.x();
    const double y = origin.y() + distance * direction.y();
    const double z = origin.z() + distance * direction.z();
    const bool isTriangle = KIND < QUADRILATERAL_YZ;
    const int axis = isTriangle ? KIND : KIND - QUADRILATERAL_YZ;
    const double a = axis == 0 ? y : x;
    const double b = axis == 2 ? y : z;
    Vector2Dd uv;
    if ( !(isTriangle ? PlanarFaceParametrization::triangle(a, b, valueRef + PLANE_VALUES, &uv)
                      : PlanarFaceParametrization::quadrilateral(a, b, valueRef + PLANE_VALUES, &uv)) ) {
        return false;
    }
    hitRef->setSide(back ? PlanarFace::Side::BACK : PlanarFace::Side::FRONT);
    hitRef->setDistance(distance);
    hitRef->setPoint(x, y, z);
    hitRef->setParameters(uv.x(), uv.y());
    return true;
}

template <int KIND, class Filter>
inline int
PlanarFaceTable::runHit(const int first, const int end, const Vector3Dd &origin, const Vector3Dd &direction,
    const bool acceptFront, const bool acceptBack, const double minimumDistance, double &inOutBestDistance,
    const bool anyHit, const Filter &filter, PlanarFace::RayHit *hitRef) const
{
    int found = -1;
    /// BORROW: `get`; valid in this function; never deleted here.
    const double *valueRef = &values.get((long int)STRIDE * first);
    for ( int i = first; i < end; i++, valueRef += STRIDE ) {
        PlanarFace::RayHit candidate;
        if ( faceHit<KIND>(valueRef, origin, direction, acceptFront, acceptBack, minimumDistance, inOutBestDistance,
                 &candidate) && filter(i) ) {
            found = i;
            *hitRef = candidate;
            inOutBestDistance = candidate.getDistance();
            if ( anyHit ) {
                break;
            }
        }
    }
    return found;
}

template <class Filter>
inline int
PlanarFaceTable::rangeHit(const int first, const int count, const Vector3Dd &origin, const Vector3Dd &direction,
    const bool acceptFront, const bool acceptBack, const double minimumDistance, double &inOutBestDistance,
    const bool anyHit, const Filter &filter, PlanarFace::RayHit *hitRef) const
{
    int found = -1;
    const int end = first + count;
    for ( int i = first; i < end && !(anyHit && found >= 0); ) {
        const int runEnd = runEnds.get(i) < end ? runEnds.get(i) : end;
        int face = -1;
        switch ( kinds.get(i) ) {
#define VITRAL_RUN(KIND) \
            case KIND: face = runHit<KIND>(i, runEnd, origin, direction, acceptFront, acceptBack, \
                minimumDistance, inOutBestDistance, anyHit, filter, hitRef); break;
            VITRAL_RUN(TRIANGLE_YZ)
            VITRAL_RUN(TRIANGLE_XZ)
            VITRAL_RUN(TRIANGLE_XY)
            VITRAL_RUN(QUADRILATERAL_YZ)
            VITRAL_RUN(QUADRILATERAL_XZ)
            VITRAL_RUN(QUADRILATERAL_XY)
#undef VITRAL_RUN
        }
        found = face >= 0 ? face : found;
        i = runEnd;
    }
    return found;
}

#endif
