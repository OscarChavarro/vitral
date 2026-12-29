#ifndef __CSG_BODY__
#define __CSG_BODY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyEvaluator.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
class CsgBodyOperand;
class CsgExpression;
class CsgRegionGrid;
class CsgTree;
class RayBoundary;

// Scene body whose solid is a CSG expression over leaf bodies it owns. Node 0
// is the root; nested nodes are identity-placed CsgTree operands, so every leaf
// keeps its own placement in the coordinates of this body, and the body's
// placement maps the whole solid to its parent. Rays are evaluated with the
// selected shared evaluator; the visible hit is the first boundary (Roth) or
// selected surface event (crossing membership) beyond VSDK::EPSILON. Surface
// detail comes from the owning leaf body, with the normal turned outward of the
// combined solid, and a leaf without material shows the material of this body.
// A failed or uncertain evaluation reports no hit. Leaves must not be edited
// after insertion; queries keep no shared scratch state, so concurrent renders
// are safe.
class CsgBody : public SimpleBody {
protected:
    // Those of the root node
    SignedDistanceQuality getLocalSignedDistanceQuality() const override;
    double localSignedDistance(const Vector3Dd& point) const override;
    bool isLocalSignedDistanceConvex() const override;
    double localSignedAdvance(const Ray& ray, double t, double length) const override;

private:
    CsgBodyEvaluator evaluator;
    double membershipTolerance;
    /// OWN: elements deleted in `CsgBody::~CsgBody`.
    java::ArrayList<CsgTree*> nodes;
    /// OWN: elements deleted in `CsgBody::~CsgBody`.
    java::ArrayList<CsgBodyOperand*> operands;
    /// OWN: elements deleted in `CsgBody::~CsgBody`.
    java::ArrayList<SimpleBody*> leaves;
    /// OWN: deleted in `CsgBody::discardRegionGrid`; null without regions, and until
    /// `prepareSignedDistance`.
    CsgRegionGrid* regionGrid;
    int regionLevels; // The ones that were asked for `regionGrid`
    void discardRegionGrid();
    bool findBoundary(const Ray& localRay, bool firstVisible, double t, RayBoundary& result) const;
    bool toLocalRay(const Ray& ray, Ray& result, Matrix4x4d& forward, Matrix4x4d& inverse) const;
    bool isLocallyMissed(const Ray& localRay) const;
    long int findLeaf(const RayBoundary& boundary) const;
    CsgBody(const CsgBody&) = delete;
    CsgBody& operator=(const CsgBody&) = delete;
public:
    bool boundsAdvance() const override { return true; }
    double getSignedDistanceSpread() const override;
    // Builds the grid of regions, or discards it with 0 levels. It has the
    // distances of the expression, so it does not depend on the placement.
    void prepareSignedDistance(int csgRegionLevels) override;
    /// BORROW (return): grid of the last `prepareSignedDistance`, or null without it; valid until
    /// the next one or a change of the expression; never deleted by the caller.
    const CsgRegionGrid* getRegionGrid() const { return regionGrid; }
    CsgBody(CsgOperation rootOperation, CsgBodyEvaluator evaluator);
    ~CsgBody() override;
    CsgBodyEvaluator getEvaluator() const;
    // World tolerance of the crossing membership tests; ignored by Roth.
    double getMembershipTolerance() const;
    bool setMembershipTolerance(double tolerance);
    // Appends an operation node under an existing node and returns its index,
    // or -1 when the parent is unknown.
    long int addNode(long int parentNode, CsgOperation operation);
    // Takes ownership of the leaf, also on failure.
    /// OWN: `leaf`: ownership passes to this body, also on failure; deleted here on failure or in
    /// the destructor.
    bool addLeaf(long int parentNode, SimpleBody* leaf);
    long int getNodeCount() const;
    long int getLeafCount() const;
    /// BORROW (return): element of `leaves`; never deleted by the caller.
    const SimpleBody* getLeaf(long int index) const;
    const CsgExpression& getExpression() const;
    // The one of this body and then those of each leaf, completed with it
    int getNumberOfAppearances() const override;
    SurfaceAppearance getAppearance(int index) const override;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    bool doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef) const override;
    // The boundary search of a CSG body takes no scratch from the workspace
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call; never deleted here.
    bool doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef,
        RayQueryWorkspace* workspaceRef) const override;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const override;
    RaySolidQueryStatus classifyRay(const Ray& ray, const RayCrossingQuery& query,
        RaySolidClassification& result) const override;
    void getWorldBounds(GeometryBounds& result) const override;
    void getSolidWorldBounds(GeometryBounds& result) const override;
    GeometryContainment classifyPointCertified(const Vector3Dd& point, double distanceTolerance) const override;
};
#endif
