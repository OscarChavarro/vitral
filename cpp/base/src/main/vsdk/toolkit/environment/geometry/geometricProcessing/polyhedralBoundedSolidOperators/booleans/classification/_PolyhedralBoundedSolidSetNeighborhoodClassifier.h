//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SET_NEIGHBORHOOD_CLASSIFIER__
#define ___POLYHEDRAL_BOUNDED_SOLID_SET_NEIGHBORHOOD_CLASSIFIER__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationNeighborhood.h"

class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidVertex;
class _SetOperationContext;
class _SetOperationCurveRay;

/**
Classifiers of the set operations (big phases 1 and 2, [MANT1988] Sec. 15.5
and 15.6): finds how the intersection curve passes through every contact
point of the two solids and inserts the null edges that separate, on each
solid, the part of its neighborhood inside the other solid from the part
outside.

Every contact is treated in the same way, as two neighborhoods with a
common centre: that of a vertex, or that of a point inside a face.

1. The directions in which the two surfaces meet are collected: an edge
along an edge, an edge in a sector, or the line of two sectors that
cross.
2. For each of them the solids are looked at in the section perpendicular
to the direction. There the surface of each solid is two half-planes, and
each half-plane is inside the other solid, outside, or on its surface with
the same or the opposite orientation. The last two are counted as inside or
outside by `countsAsInside`, the rule of [MANT1988] Sec. 15.6.2.
The curve runs along the direction when the two half-planes of a solid
differ. The answer depends on the faces around the direction only, so the
two ends of a segment of the curve agree, and both solids do.
3. The rays of the curve are taken in pairs, and each pair gives a null
edge on each solid. A pair is always next to each other around both
neighborhoods, so the null edges can be nested without crossing.

The book gives the same rules as tables of cases for sectors and edges
(Programs 15.8 to 15.11), which reclassify an edge on the surface of the
other solid from the sector in which they find it. An edge shared by the
two solids could then go with one side at one of its ends and with the
other side at the other end, and the curve did not close.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetNeighborhoodClassifier`.
*/
class _PolyhedralBoundedSolidSetNeighborhoodClassifier
    : public _PolyhedralBoundedSolidOperator {
public:
    /**
    Classifies the contacts found by generate and fills `ctx.sonea`,
    `ctx.soneb` (the null edges, in pairs), `ctx.rays` and
    `ctx.insideByVertex`.
    @throws NonManifoldBooleanResultException when the parts of the two
            solids that belong to the result touch at a contact without
            being joined there by the intersection curve
    */
    /// BORROW: `solidARef`, `solidBRef`: operand solid of the caller, edited in place; never
    /// deleted here.
    static void classify(int op, PolyhedralBoundedSolid* solidARef,
        PolyhedralBoundedSolid* solidBRef, _SetOperationContext& ctx);

    /**
    Side on which a part of the surface of `solid` is counted. Surface on
    the surface of the other solid is counted so that the result has one
    copy of it when it belongs to the result and none otherwise
    ([MANT1988] Sec. 15.6.2, Program 15.10). This is the same as growing A a
    little for the union and shrinking it for the other operations.
    */
    static bool countsAsInside(int solid, int state, int op);

    /**
    `countsAsInside` for surface on the surface of the other solid.
    */
    static bool sharedSurfaceCountsAsInside(int solid, bool sameOrientation,
        int op);

    /** True when the result takes that part of the surface of `solid`. */
    static bool isKept(int solid, bool inside, int op);

private:
    /** A contact point: its neighborhoods and the rays around each one. */
    class _Contact {
    public:
        /// OWN: built in `buildNeighborhoods`; elements deleted in the destructor of the contact.
        _SetOperationNeighborhood* side[2];
        /// ARENA: vertex of an operand solid, null when it is on a face; deleted with that solid.
        _PolyhedralBoundedSolidVertex* vertexRef[2];
        /// ARENA: face of an operand solid, null for two vertices; deleted with that solid.
        _PolyhedralBoundedSolidFace* faceRef;
        /// ARENA: ray of `_SetOperationContext::ownedRays`; deleted with the context.
        java::ArrayList<_SetOperationCurveRay*> around[2];

        /** Faces of A, and the face of B on the same plane for each one. */
        /// ARENA: faces of an operand solid; deleted with that solid.
        java::ArrayList<_PolyhedralBoundedSolidFace*> coplanarOfA;
        /// ARENA: faces of an operand solid; deleted with that solid.
        java::ArrayList<_PolyhedralBoundedSolidFace*> coplanarOfB;

        _Contact();
        ~_Contact();
        /// ARENA: `faceOfARef`, `faceOfBRef`: face of the solid's `polygonsList`; deleted with the
        /// solid.
        void addCoplanarFaces(_PolyhedralBoundedSolidFace* faceOfARef,
            _PolyhedralBoundedSolidFace* faceOfBRef);
        void buildNeighborhoods(
            _SetOperationNeighborhood::FaceNormals& normals);

    private:
        _Contact(const _Contact& other);
        _Contact& operator=(const _Contact& other);
    };

    /**
    What is found walking around a vertex while null edges are inserted:
    a half-edge that starts at it, or a ray in one of its corners.
    */
    class _Token {
    public:
        /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
        _PolyhedralBoundedSolidHalfEdge* halfEdgeRef;
        /// ARENA: ray of `_SetOperationContext::ownedRays`; deleted with the context.
        _SetOperationCurveRay* rayRef;

        // Only used by ArrayList
        _Token() : halfEdgeRef(nullptr), rayRef(nullptr) {}
        /// ARENA: `halfEdgeRef`: half-edge of the `halfEdgesList` of its loop; deleted with the
        /// solid.
        /// ARENA: `rayRef`: ray of `_SetOperationContext::ownedRays`; deleted with the context.
        _Token(_PolyhedralBoundedSolidHalfEdge* halfEdgeRef,
               _SetOperationCurveRay* rayRef)
            : halfEdgeRef(halfEdgeRef), rayRef(rayRef) {}
    };

    int operation;
    /// BORROW: operand solid of the caller, edited in place; never deleted here.
    PolyhedralBoundedSolid* solidsRef[2];
    /// BORROW: context of the set operation; must outlive this object; never deleted here.
    _SetOperationContext& ctx;
    _SetOperationNeighborhood::FaceNormals faceNormals;

    /** Vertex or face of the other solid that each vertex touches. */
    /// ARENA: vertices of an operand solid; deleted with that solid.
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*> vertexContacts;
    /// ARENA: faces of an operand solid; deleted with that solid.
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidFace*> faceContacts;

    /// ARENA: contact of `ownedContacts`; deleted with the classifier.
    java::HashMap<_PolyhedralBoundedSolidVertex*, _Contact*> contactOf;

    /** C++ port note: Java leaves the contacts to the garbage collector. */
    /// OWN: elements deleted in
    /// `_PolyhedralBoundedSolidSetNeighborhoodClassifier::~_PolyhedralBoundedSolidSetNeighborhoodClassifier`.
    java::ArrayList<_Contact*> ownedContacts;

    // C++ port note: Java's `get` of the maps above, null when missing
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* vertexContactOf(
        _PolyhedralBoundedSolidVertex* vRef);
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* faceContactOf(
        _PolyhedralBoundedSolidVertex* vRef);
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// ARENA (return): contact of `ownedContacts`; deleted with the classifier.
    _Contact* contactAt(_PolyhedralBoundedSolidVertex* vRef);
    /// ARENA (return): contact of `ownedContacts`; deleted with the classifier.
    _Contact* newContact();

    _PolyhedralBoundedSolidSetNeighborhoodClassifier(const _PolyhedralBoundedSolidSetNeighborhoodClassifier&) = delete;
    _PolyhedralBoundedSolidSetNeighborhoodClassifier& operator=(const _PolyhedralBoundedSolidSetNeighborhoodClassifier&) = delete;
    ~_PolyhedralBoundedSolidSetNeighborhoodClassifier();
    /// BORROW: `solidARef`, `solidBRef`: operand solid of the caller, edited in place; never
    /// deleted here.
    _PolyhedralBoundedSolidSetNeighborhoodClassifier(int op,
        PolyhedralBoundedSolid* solidARef, PolyhedralBoundedSolid* solidBRef,
        _SetOperationContext& ctx);
    java::ArrayList<_Contact*> contacts();
    /// BORROW: `vRef`: valid during the call; never deleted here.
    bool isFree(_PolyhedralBoundedSolidVertex* vRef);
    void addVertexOnFace(_PolyhedralBoundedSolidSetOperatorVertexFace& found,
        int solidOfVertex, java::ArrayList<_Contact*>& contacts);
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    bool touches(_PolyhedralBoundedSolidVertex* vRef,
        _PolyhedralBoundedSolidFace* faceRef);
    /// ARENA: `contactRef`: contact of `ownedContacts`; deleted with the classifier.
    void findCoplanarFaces(_Contact* contactRef);
    /// ARENA: `firstRef`: contact of `ownedContacts`; deleted with the classifier.
    /// BORROW: `faceOfARef`, `faceOfBRef`: valid during the call; never deleted here.
    java::ArrayList<_Contact*> cornersOfOverlap(_Contact* firstRef,
        _PolyhedralBoundedSolidFace* faceOfARef,
        _PolyhedralBoundedSolidFace* faceOfBRef);
    bool haveDifferentDirections(
        const java::ArrayList<_PolyhedralBoundedSolidHalfEdge*>& spokes);
    /// BORROW: `contactRef`, `faceOfARef`, `faceOfBRef`: valid during the call; never deleted here.
    java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> sharedSpokes(
        _Contact* contactRef, _PolyhedralBoundedSolidFace* faceOfARef,
        _PolyhedralBoundedSolidFace* faceOfBRef);
    /// BORROW: `sideRef`, `ownRef`, `otherRef`: valid during the call; never deleted here.
    void addSharedSpokes(_SetOperationNeighborhood* sideRef,
        _PolyhedralBoundedSolidFace* ownRef, _PolyhedralBoundedSolidFace* otherRef,
        java::ArrayList<_PolyhedralBoundedSolidHalfEdge*>& shared);
    /// BORROW: `contactRef`, `faceOfARef`, `faceOfBRef`: valid during the call; never deleted here.
    static bool areCoplanar(_Contact* contactRef,
        _PolyhedralBoundedSolidFace* faceOfARef,
        _PolyhedralBoundedSolidFace* faceOfBRef);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    static bool areCoplanar(_Contact* contactRef, int solid, int sector,
        int otherSector);
    /// BORROW: `ownRef`, `otherRef`: valid during the call; never deleted here.
    int sideOfSpoke(_SetOperationNeighborhood* ownRef, int spoke,
        _SetOperationNeighborhood* otherRef, int otherSector);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    void findRays(_Contact* contactRef);
    /// BORROW: `ownRef`, `otherRef`: valid during the call; never deleted here.
    int spokeAlong(_SetOperationNeighborhood* ownRef, int spoke,
        _SetOperationNeighborhood* otherRef);
    /// BORROW: `ownRef`, `otherRef`: valid during the call; never deleted here.
    int sectorAlong(_SetOperationNeighborhood* ownRef, int spoke,
        _SetOperationNeighborhood* otherRef);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    /// ARENA (return): ray of `_SetOperationContext::ownedRays`; deleted with the context.
    _SetOperationCurveRay* meeting(_Contact* contactRef, const Vector3Dd& vector,
        int placeA, bool alongSpokeA, int placeB, bool alongSpokeB);
    /// BORROW: `rayRef`, `heRef`: valid during the call; never deleted here.
    static void nameEdge(_SetOperationCurveRay* rayRef, int kind,
        _PolyhedralBoundedSolidHalfEdge* heRef);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    void addCrossing(_Contact* contactRef, int i, int j, int sign,
        java::ArrayList<_SetOperationCurveRay*>& meetings);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    bool crosses(_Contact* contactRef, int solid, int sector, int otherSector,
        int sign);
    /// BORROW: `contactRef`, `rayRef`: valid during the call; never deleted here.
    void classifySides(_Contact* contactRef, _SetOperationCurveRay* rayRef);
    /// BORROW: `angleRef`, `coplanarWithRef`: valid during the call; never deleted here.
    static int stateOf(const double angleRef[2][2],
        const int coplanarWithRef[2][2], int solid, int which);
    /// BORROW: `sideRef`, `rayRef`: valid during the call; never deleted here.
    static int sectorOf(_SetOperationNeighborhood* sideRef,
        _SetOperationCurveRay* rayRef, int solid, int which);
    /// BORROW: `sideRef`, `rayRef`: valid during the call; never deleted here.
    static Vector3Dd halfPlane(_SetOperationNeighborhood* sideRef,
        _SetOperationCurveRay* rayRef, int solid, int which);
    /// BORROW: `contactRef`, `rayRef`: valid during the call; never deleted here.
    int sideOfHalfPlane(_Contact* contactRef, _SetOperationCurveRay* rayRef,
        int which, int i, int j);
    static double positive(double angle);
    static double wrapped(double angle);
    static double turn(const Vector3Dd& from, const Vector3Dd& to,
        const Vector3Dd& axis);
    bool isKept(int solid, bool inside);
    /// BORROW: `firstRef`, `secondRef`: valid during the call; never deleted here.
    static bool comesBefore(_SetOperationCurveRay* firstRef,
        _SetOperationCurveRay* secondRef, int solid);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    void sortAround(_Contact* contactRef, int solid);
    /// BORROW: `howRef`: valid during the call; never deleted here.
    static NonManifoldBooleanResultException touching(const Vector3Dd& point,
        const char* howRef);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    void checkIsolatedContact(_Contact* contactRef,
        java::ArrayList<_SetOperationCurveRay*>& meetings);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    void checkSingleNeighborhood(_Contact* contactRef);
    /// BORROW: `contactRef`, `rayRef`: valid during the call; never deleted here.
    /// ARENA (return): ray of `_SetOperationContext::ownedRays`; deleted with the context.
    _SetOperationCurveRay* acrossKept(_Contact* contactRef,
        _SetOperationCurveRay* rayRef, int solid);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    void insertNullEdges(_Contact* contactRef);
    /// BORROW: `foundRef`: valid during the call; never deleted here.
    void findPair(java::ArrayList<_SetOperationCurveRay*>& aroundA,
        java::ArrayList<_SetOperationCurveRay*>& aroundB, int foundRef[2]);
    /// BORROW: `contactRef`: valid during the call; never deleted here.
    static java::ArrayList<_Token> tokensAround(_Contact* contactRef, int solid);
    int nextVertexId(int solid);
    /// BORROW: `sideRef`: valid during the call; never deleted here.
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* pointInsideFace(int solid,
        _SetOperationNeighborhood* sideRef, java::ArrayList<_Token>& tokens);
    /// BORROW: `rayRef`: valid during the call; never deleted here.
    static int indexOf(java::ArrayList<_Token>& tokens,
        _SetOperationCurveRay* rayRef);
    /// BORROW: `firstRef`, `secondRef`, `centerRef`: valid during the call; never deleted here.
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* separate(int solid,
        java::ArrayList<_Token>& tokens, _SetOperationCurveRay* firstRef,
        _SetOperationCurveRay* secondRef, _PolyhedralBoundedSolidVertex* centerRef);
};

#endif
