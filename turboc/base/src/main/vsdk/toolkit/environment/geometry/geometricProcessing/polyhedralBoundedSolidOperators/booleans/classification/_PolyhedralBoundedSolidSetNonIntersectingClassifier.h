//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___PBS_ST_NN_INTRSCTNG_CLSSFR__
#define ___PBS_ST_NN_INTRSCTNG_CLSSFR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"

class InfinitePlane;
class PolyhedralBoundedSolid;
class PolyhedralBoundedSolidFaceGeometry;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidLoop;
class _PolyhedralBoundedSolidVertex;

/**
Containment of points and shells, and contacts of area, for the set
operations: what decides a part of a solid that no intersection curve
crosses ([MANT1988] Sec. 15.4).

C++ counterpart of Java's `_PolyhedralBoundedSolidSetNonIntersectingClassifier`.
*/
class _PolyhedralBoundedSolidSetNonIntersectingClassifier
    : public _PolyhedralBoundedSolidOperator {
public:
    typedef ArrayList<PolyhedralBoundedSolidFaceGeometry*> FaceGeometryList;

    /**
    Lamina policy for the intersection of solids that share part of a face
    and nothing else: adds the shared parts to `outRes` as laminae.
    */
    static void appendContactLaminae(PolyhedralBoundedSolid* inSolidA,
        PolyhedralBoundedSolid* inSolidB, PolyhedralBoundedSolid* outRes);

    /**
    Witness test used to tell a right empty result from a lost solid: true
    when some point is interior to both solids. The operands must be intact.
    */
    static BOOLEAN interiorsOverlap(PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB);

    /**
    Witness test for A \ B: true when a vertex or a face interior witness
    of `solidA` lies strictly outside `solidB`.
    */
    static BOOLEAN hasBoundaryPointOutside(PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB);

    /**
    A point strictly inside the face (see the implementation).
    @return false when there is none (Java null)
    */
    static BOOLEAN faceInteriorWitness(_PolyhedralBoundedSolidFace* face,
        Vector3Dd& out);

    /**
    Classifies `point` against `solid` (INSIDE, OUTSIDE or LIMIT), with the
    face snapshots `facePlanes` of `solid`.
    */
    static int classifyPointAgainstSolid(PolyhedralBoundedSolid* solid,
        const FaceGeometryList& facePlanes,
        const Vector3Dd& point);

    /**
    @param surfaceTolerance distance to the surface of the solid up to which
           the answer is LIMIT
    */
    static int classifyPointAgainstSolid(PolyhedralBoundedSolid* solid,
        const FaceGeometryList& facePlanes,
        const Vector3Dd& point, double surfaceTolerance);

#ifdef __TURBOC__
public:
#else
private:
#endif
    typedef ArrayList<Vector3Dd> Polygon;

    /**
    Face snapshots of every face of a solid, indexed by face position,
    owned by this holder (the Java `precomputeFacePlanes` array). Only
    valid while the solid is not mutated.
    */
    class FacePlanes {
    public:
        explicit FacePlanes(PolyhedralBoundedSolid* solid);
        ~FacePlanes();
        const FaceGeometryList& all() const;
    private:
        FaceGeometryList geometry;
        FacePlanes(const FacePlanes&);
        FacePlanes& operator=(const FacePlanes&);
    };

    _PolyhedralBoundedSolidSetNonIntersectingClassifier();

    static BOOLEAN isConvex(_PolyhedralBoundedSolidFace* face);
    static BOOLEAN hasConfirmedInteriorOverlap(PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB);
    static BOOLEAN someFaceWitnessIsOutside(PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB,
        const FaceGeometryList& planesB);
    static double polygonArea(const Polygon& points);
    static BOOLEAN coplanarFaces(_PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static BOOLEAN partialCoplanarFaceAreaOverlap(
        _PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static Polygon coplanarFaceIntersectionPolygon(
        _PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static void appendFaceVerticesInsideOther(Polygon& points,
        _PolyhedralBoundedSolidFace* source,
        _PolyhedralBoundedSolidFace* target);
    static void appendBoundaryIntersections(Polygon& points,
        _PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static void appendLoopIntersections(Polygon& points,
        _PolyhedralBoundedSolidLoop* loopA,
        _PolyhedralBoundedSolidLoop* loopB,
        int dominantCoordinate);
    static void appendSegmentIntersection(Polygon& points,
        _PolyhedralBoundedSolidHalfEdge* heA,
        _PolyhedralBoundedSolidHalfEdge* heB,
        int dominantCoordinate);
    static double cross2D(const Vector2Dd& a, const Vector2Dd& b);
    static void appendUniquePoint(Polygon& points, const Vector3Dd& point);
    static void sortCoplanarPolygon(Polygon& points, const Vector3Dd& normal);
    static double coplanarPolygonAreaMagnitude(const Polygon& points,
        const Vector3Dd& normal);
    static PolyhedralBoundedSolid* createLaminaFromPolygon(
        const Polygon& points);
    static BOOLEAN faceHasInteriorVertexOrEdgeMidpoint(
        _PolyhedralBoundedSolidFace* source,
        _PolyhedralBoundedSolidFace* target);
    static BOOLEAN faceBoundariesCrossProperly(
        _PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static BOOLEAN loopsCrossProperly(_PolyhedralBoundedSolidLoop* loopA,
        _PolyhedralBoundedSolidLoop* loopB, int dominantCoordinate);
    static int dominantCoordinateForFace(_PolyhedralBoundedSolidFace* face);
    static Vector2Dd projectPointTo2D(const Vector3Dd& in,
        int dominantCoordinate);
    static double orientation2D(const Vector2Dd& a, const Vector2Dd& b,
        const Vector2Dd& c);
    static BOOLEAN segmentsCrossProperly2D(const Vector2Dd& a1,
        const Vector2Dd& a2, const Vector2Dd& b1, const Vector2Dd& b2);
};

#endif
