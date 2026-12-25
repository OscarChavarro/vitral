//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___SET_OPERATION_CURVE_RAY__
#define ___SET_OPERATION_CURVE_RAY__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;

/**
The intersection curve as it leaves one contact point of the two solids in
one direction. The neighborhood classifier ([MANT1988] Sec. 15.6) creates
the rays and leaves on each solid one half of a null edge for each of them;
connect ([MANT1988] Sec. 15.7) joins that half with the one of the ray that
comes back along the same segment.

The arrays have one element for each solid: `A` and `B`.

C++ port note: the rays belong to the context of the operation (see
`_SetOperationContext::newRay`).
*/
class _SetOperationCurveRay {
public:
    enum {
        A = 0,
        B = 1
    };

    /** Kinds of segment the ray runs along, in order of preference. */
    enum {
        ALONG_EDGE_OF_A = 0,
        ALONG_EDGE_OF_B = 1,
        ACROSS_TWO_FACES = 2
    };

private:
    /** Contact point and unit direction. */
    Vector3Dd position;
    Vector3Dd direction;

    /**
    Place on each neighborhood: index of the spoke the ray runs along, or of
    the sector it crosses, and whether it is a spoke.
    */
    int place[2];
    BOOLEAN alongSpoke[2];

    /** Counterclockwise angle from the spoke of the sector, inside it. */
    double angle[2];

    /**
    Side of the surface of each solid just before and just after the ray,
    walking around the contact point: true when that part of the surface is
    counted as inside the other solid.
    */
    BOOLEAN insideBefore[2];
    BOOLEAN insideAfter[2];

    /** Segment: kind, and identifiers of its edge or of its two faces. */
    int segmentKind;
    int segmentId1;
    int segmentId2;

    /** Half of the null edge left for this ray on each solid. */
    _PolyhedralBoundedSolidHalfEdge* end[2];

    /** Faces crossed, for segments of kind `ACROSS_TWO_FACES`. */
    _PolyhedralBoundedSolidFace* face[2];

public:
    _SetOperationCurveRay(const Vector3Dd& position,
        const Vector3Dd& direction);

    const Vector3Dd &getPosition() const { return position; }
    const Vector3Dd &getDirection() const { return direction; }
    const int *getPlace() const { return place; }
    int *getPlace() { return place; }
    const BOOLEAN *getAlongSpoke() const { return alongSpoke; }
    BOOLEAN *getAlongSpoke() { return alongSpoke; }
    const double *getAngle() const { return angle; }
    double *getAngle() { return angle; }
    const BOOLEAN *getInsideBefore() const { return insideBefore; }
    BOOLEAN *getInsideBefore() { return insideBefore; }
    const BOOLEAN *getInsideAfter() const { return insideAfter; }
    BOOLEAN *getInsideAfter() { return insideAfter; }
    int getSegmentKind() const { return segmentKind; }
    void setSegmentKind(int value) { segmentKind = value; }
    int getSegmentId1() const { return segmentId1; }
    void setSegmentId1(int value) { segmentId1 = value; }
    int getSegmentId2() const { return segmentId2; }
    void setSegmentId2(int value) { segmentId2 = value; }
    _PolyhedralBoundedSolidHalfEdge *const *getEnd() const { return end; }
    _PolyhedralBoundedSolidHalfEdge **getEnd() { return end; }
    _PolyhedralBoundedSolidFace *const *getFace() const { return face; }
    _PolyhedralBoundedSolidFace **getFace() { return face; }
};

#endif
