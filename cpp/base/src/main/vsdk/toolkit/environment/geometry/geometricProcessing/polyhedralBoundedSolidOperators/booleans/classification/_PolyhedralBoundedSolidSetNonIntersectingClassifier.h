//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SET_NON_INTERSECTING_CLASSIFIER__
#define ___POLYHEDRAL_BOUNDED_SOLID_SET_NON_INTERSECTING_CLASSIFIER__

#include "java/util/Collections.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"

class InfinitePlane;
class PolyhedralBoundedSolidFaceGeometry;
class PolyhedralBoundedSolid;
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
    /**
    Lamina policy for the intersection of solids that share part of a face
    and nothing else: adds the shared parts to `outResRef` as laminae.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`, `outResRef`: valid during the call; never deleted
    /// here.
    static void appendContactLaminae(PolyhedralBoundedSolid* inSolidARef,
        PolyhedralBoundedSolid* inSolidBRef, PolyhedralBoundedSolid* outResRef);

    /**
    Witness test used to tell a right empty result from a lost solid
    (Fable5.2Analysis.md Stage F step 4): true when some point is interior
    to both solids, so their intersection cannot be empty. The operands
    must be intact (not consumed by a set operation).
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call; never deleted here.
    static bool interiorsOverlap(PolyhedralBoundedSolid* solidARef,
        PolyhedralBoundedSolid* solidBRef);

    /**
    Witness test for A \ B: true when a vertex or a face interior witness
    of `solidARef` lies strictly outside `solidBRef`.
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call; never deleted here.
    static bool hasBoundaryPointOutside(PolyhedralBoundedSolid* solidARef,
        PolyhedralBoundedSolid* solidBRef);

    /**
    A point strictly inside the face (see the implementation).
    @return false when there is none (Java null)
    */
    /// BORROW: `faceRef`, `outRef`: valid during the call; never deleted here.
    static bool faceInteriorWitness(_PolyhedralBoundedSolidFace* faceRef,
        Vector3Dd* outRef);

    /**
    Classifies `point` against `solidRef` (INSIDE, OUTSIDE or LIMIT), with the
    face snapshots `facePlanes` of `solidRef`.
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static int classifyPointAgainstSolid(PolyhedralBoundedSolid* solidRef,
        const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& facePlanes,
        const Vector3Dd& point);

    /**
    @param surfaceTolerance distance to the surface of the solid up to which
           the answer is LIMIT
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static int classifyPointAgainstSolid(PolyhedralBoundedSolid* solidRef,
        const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& facePlanes,
        const Vector3Dd& point, double surfaceTolerance);

private:
    typedef java::ArrayList<Vector3Dd> Polygon;

    /**
    Face snapshots of every face of a solid, indexed by face position,
    owned by this holder (the Java `precomputeFacePlanes` array). Only
    valid while the solid is not mutated.
    */
    class FacePlanes {
    public:
        /// BORROW: `solidRef`: valid during the call; never deleted here.
        explicit FacePlanes(PolyhedralBoundedSolid* solidRef);
        ~FacePlanes();
        const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& list() const;
    private:
        /// OWN: elements deleted in the destructor through
        /// `PolyhedralBoundedSolidFaceGeometry::release`.
        java::ArrayList<PolyhedralBoundedSolidFaceGeometry*> planes;
        FacePlanes(const FacePlanes&);
        FacePlanes& operator=(const FacePlanes&);
    };

    _PolyhedralBoundedSolidSetNonIntersectingClassifier();

    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static bool isConvex(_PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `solidARef`, `solidBRef`: valid during the call; never deleted here.
    static bool hasConfirmedInteriorOverlap(PolyhedralBoundedSolid* solidARef,
        PolyhedralBoundedSolid* solidBRef);
    /// BORROW: `solidARef`, `solidBRef`: valid during the call; never deleted here.
    static bool someFaceWitnessIsOutside(PolyhedralBoundedSolid* solidARef,
        PolyhedralBoundedSolid* solidBRef,
        const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& planesB);
    static double polygonArea(const Polygon& points);
    /// BORROW: `faceARef`, `faceBRef`: valid during the call; never deleted here.
    static bool coplanarFaces(_PolyhedralBoundedSolidFace* faceARef,
        _PolyhedralBoundedSolidFace* faceBRef);
    /// BORROW: `faceARef`, `faceBRef`: valid during the call; never deleted here.
    static bool partialCoplanarFaceAreaOverlap(
        _PolyhedralBoundedSolidFace* faceARef,
        _PolyhedralBoundedSolidFace* faceBRef);
    /// BORROW: `faceARef`, `faceBRef`: valid during the call; never deleted here.
    static Polygon coplanarFaceIntersectionPolygon(
        _PolyhedralBoundedSolidFace* faceARef,
        _PolyhedralBoundedSolidFace* faceBRef);
    /// BORROW: `sourceRef`, `targetRef`: valid during the call; never deleted here.
    static void appendFaceVerticesInsideOther(Polygon& points,
        _PolyhedralBoundedSolidFace* sourceRef,
        _PolyhedralBoundedSolidFace* targetRef);
    /// BORROW: `faceARef`, `faceBRef`: valid during the call; never deleted here.
    static void appendBoundaryIntersections(Polygon& points,
        _PolyhedralBoundedSolidFace* faceARef,
        _PolyhedralBoundedSolidFace* faceBRef);
    /// BORROW: `loopARef`, `loopBRef`: valid during the call; never deleted here.
    static void appendLoopIntersections(Polygon& points,
        _PolyhedralBoundedSolidLoop* loopARef,
        _PolyhedralBoundedSolidLoop* loopBRef,
        int dominantCoordinate);
    /// BORROW: `heARef`, `heBRef`: valid during the call; never deleted here.
    static void appendSegmentIntersection(Polygon& points,
        _PolyhedralBoundedSolidHalfEdge* heARef,
        _PolyhedralBoundedSolidHalfEdge* heBRef,
        int dominantCoordinate);
    static double cross2D(const Vector2Dd& a, const Vector2Dd& b);
    static void appendUniquePoint(Polygon& points, const Vector3Dd& point);
    static void sortCoplanarPolygon(Polygon& points, const Vector3Dd& normal);
    static double coplanarPolygonAreaMagnitude(const Polygon& points,
        const Vector3Dd& normal);
    /// OWN (return): new solid; the caller deletes it.
    static PolyhedralBoundedSolid* createLaminaFromPolygon(
        const Polygon& points);
    /// BORROW: `sourceRef`, `targetRef`: valid during the call; never deleted here.
    static bool faceHasInteriorVertexOrEdgeMidpoint(
        _PolyhedralBoundedSolidFace* sourceRef,
        _PolyhedralBoundedSolidFace* targetRef);
    /// BORROW: `faceARef`, `faceBRef`: valid during the call; never deleted here.
    static bool faceBoundariesCrossProperly(
        _PolyhedralBoundedSolidFace* faceARef,
        _PolyhedralBoundedSolidFace* faceBRef);
    /// BORROW: `loopARef`, `loopBRef`: valid during the call; never deleted here.
    static bool loopsCrossProperly(_PolyhedralBoundedSolidLoop* loopARef,
        _PolyhedralBoundedSolidLoop* loopBRef, int dominantCoordinate);
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static int dominantCoordinateForFace(_PolyhedralBoundedSolidFace* faceRef);
    static Vector2Dd projectPointTo2D(const Vector3Dd& in,
        int dominantCoordinate);
    static double orientation2D(const Vector2Dd& a, const Vector2Dd& b,
        const Vector2Dd& c);
    static bool segmentsCrossProperly2D(const Vector2Dd& a1,
        const Vector2Dd& a2, const Vector2Dd& b1, const Vector2Dd& b2);
};

#endif
