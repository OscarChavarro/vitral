#ifndef __POLYHEDRAL_BOUNDED_SOLID__
#define __POLYHEDRAL_BOUNDED_SOLID__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/dataStructures/CircularArrayList.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
class Ray;
class RayHit;
class Vector3Dd;
class InfinitePlane;
class PolyhedralDistanceField;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidVertex;
class _PolyhedralBoundedSolidLoop;
class _PolyhedralBoundedSolidHalfEdge;

class PolyhedralBoundedSolid : public Solid {
public:
    static const int PLUS = 1;
    static const int MINUS = 0;

private:
    /// OWN: elements deleted in the destructor; this solid is the table of its nodes.
    CircularArrayList<_PolyhedralBoundedSolidFace*> polygonsList;
    /// OWN: elements deleted in the destructor; this solid is the table of its nodes.
    CircularArrayList<_PolyhedralBoundedSolidEdge*> edgesList;
    /// OWN: elements deleted in the destructor; this solid is the table of its nodes.
    CircularArrayList<_PolyhedralBoundedSolidVertex*> verticesList;
    int maxVertexId;
    int maxFaceId;
    bool modelIsValid;

    // C++ port: nodes unlinked by the Euler operators (see retire*). Java
    // leaves them to its garbage collector.
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    java::ArrayList<_PolyhedralBoundedSolidFace*> retiredFaces;
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    java::ArrayList<_PolyhedralBoundedSolidLoop*> retiredLoops;
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> retiredHalfEdges;
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    java::ArrayList<_PolyhedralBoundedSolidEdge*> retiredEdges;
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    java::ArrayList<_PolyhedralBoundedSolidVertex*> retiredVertices;

    /// OWN: deleted in `PolyhedralBoundedSolid::clearVisibilityQueryCache`.
    InfinitePlane** queryPlaneCache;
    /// OWN: deleted in `PolyhedralBoundedSolid::clearVisibilityQueryCache`.
    double* queryFaceAabb;
    /// OWN: deleted in `PolyhedralBoundedSolid::clearVisibilityQueryCache`.
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext* queryNumericContext;
    int queryFaceCount;

    /// OWN: deleted in the destructor and when `prepareSignedDistance` replaces it; null until then.
    PolyhedralDistanceField* distanceField;

    /// BORROW: `faceRef`: valid during the call; never deleted here.
    void computeFaceAabb(_PolyhedralBoundedSolidFace* faceRef, int index);
    bool rayReachesFaceAabb(
        const Vector3Dd& origin,
        double dirX,
        double dirY,
        double dirZ,
        double maxT,
        int faceIndex,
        double pad);
    void clearVisibilityQueryCache();

public:
    PolyhedralBoundedSolid();
    PolyhedralBoundedSolid(const PolyhedralBoundedSolid&) = delete;
    PolyhedralBoundedSolid& operator=(const PolyhedralBoundedSolid&) = delete;
    virtual ~PolyhedralBoundedSolid() override;

    // C++ port: the Euler operators hand the nodes they unlink to these
    // methods instead of deleting them, since the callers may still read
    // them after the operator returns (Java leaves them to its garbage
    // collector). The solid deletes them when it is deleted. A retired face
    // or loop must not hold nodes anymore: its list is emptied here, without
    // deleting the elements.
    /// OWN: `face`: passes to `retiredFaces`; deleted in the destructor of the solid.
    void retireFace(_PolyhedralBoundedSolidFace* face);
    /// OWN: `loop`: passes to `retiredLoops`; deleted in the destructor of the solid.
    void retireLoop(_PolyhedralBoundedSolidLoop* loop);
    /// OWN: `he`: passes to `retiredHalfEdges`; deleted in the destructor of the solid.
    void retireHalfEdge(_PolyhedralBoundedSolidHalfEdge* he);
    /// OWN: `edge`: passes to `retiredEdges`; deleted in the destructor of the solid.
    void retireEdge(_PolyhedralBoundedSolidEdge* edge);
    /// OWN: `vertex`: passes to `retiredVertices`; deleted in the destructor of the solid.
    void retireVertex(_PolyhedralBoundedSolidVertex* vertex);
    /**
    C++ port: a boolean operation moves nodes between the copies of its
    operands and its result, and a node can stay listed in more than one of
    them for a while. This removes, from the lists of this solid (live and
    retired), every node that `referenceRef` lists (live or retired), so that
    each node has one owner.
    */
    /// BORROW: `referenceRef`: valid during the call; never deleted here.
    void unlistNodesOwnedBy(PolyhedralBoundedSolid* referenceRef);

    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* findFace(int id);
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* findVertex(int id);

    CircularArrayList<_PolyhedralBoundedSolidFace*>& getPolygonsList();
    void setPolygonsList(CircularArrayList<_PolyhedralBoundedSolidFace*>& polygonsList);
    CircularArrayList<_PolyhedralBoundedSolidEdge*>& getEdgesList();
    void setEdgesList(CircularArrayList<_PolyhedralBoundedSolidEdge*>& edgesList);
    CircularArrayList<_PolyhedralBoundedSolidVertex*>& getVerticesList();
    void setVerticesList(CircularArrayList<_PolyhedralBoundedSolidVertex*>& verticesList);

    int getMaxVertexId() const;
    void setMaxVertexId(int maxVertexId);
    int getMaxFaceId() const;
    void setMaxFaceId(int maxFaceId);

    // The other overloads of the base (the one with the workspace) stay visible
    using Solid::doIntersectionFirstHit;
    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOutRay) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const override;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const override;
    virtual void getBounds(GeometryBounds& result) const override;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const override;

    /** @return the field of the last `prepareSignedDistance`, or null */
    /// BORROW (return): attribute `distanceField`; never deleted by the caller.
    const PolyhedralDistanceField* getDistanceField() const { return distanceField; }

    /**
    The distance of `PolyhedralDistanceField`, for the solid of the last
    `prepareSignedDistance`: the faces, edges and vertices do not notify their
    changes. `Unsupported` before it, and if the faces do not enclose a volume.
    */
    virtual SignedDistanceQuality getSignedDistanceQuality() const override;
    virtual double signedDistance(const Vector3Dd& point) const override;
    virtual bool isSignedDistanceConvex() const override;
    virtual void prepareSignedDistance() override;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual void doSignedDistanceInformation(const Ray& ray, double t, RayHit* outHitRef) const override;

    bool isValid() const;
    void setValidationState(bool flag);

    /// BORROW: `otherRef`: valid during the call; never deleted here.
    void merge(PolyhedralBoundedSolid* otherRef);

    void beginVisibilityQueries();
    void endVisibilityQueries();
    bool visibilityQueriesActive() const;
    /**
    The plane of a face: the one of the cache during visibility queries, or
    else `outStorage`, where the plane is computed.
    @return null when there is no such face or it has no plane
    */
    /// BORROW (return): plane of `queryPlaneCache` or address of `outStorage`; never deleted by the
    /// caller.
    InfinitePlane* cachedFacePlane(int faceIndex, InfinitePlane& outStorage);
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext queryToleranceContext();
    bool queryRayReachesFace(
        const Vector3Dd& origin,
        double dirX,
        double dirY,
        double dirZ,
        double maxT,
        int faceIndex,
        double pad);
    bool queryPointNearFace(
        const Vector3Dd& point,
        int faceIndex,
        double pad);

    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance) override;
    virtual int computeQuantitativeInvisibility(const Vector3Dd& origin, const Vector3Dd& p) override;
    static int compareValue(double a, double b, double tolerance);
    void revert();

    /**
    @return a textual dump of the vertices, edges, faces and loops of the
    solid, as Java `toString`
    */
    java::String toString();

    /**
    A structural copy of this solid, as every other volume returns a new
    solid. A caller that only reads avoids the copy when it checks first if
    the geometry is a `PolyhedralBoundedSolid`.
    */
    /// OWN (return): new solid; the caller deletes it.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() override;
};

#endif
