#include <cmath>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RayInstanceStep.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRegionGrid.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSolidBounds.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

CsgBody::CsgBody(CsgOperation rootOperation, CsgBodyEvaluator value)
    : evaluator(value), membershipTolerance(1.0e-6), nodes(4), operands(4), leaves(4),
      regionGrid(nullptr), regionLevels(0)
{
    nodes.add(new CsgTree(rootOperation));
}

CsgBody::~CsgBody()
{
    discardRegionGrid();
    for (long int i = 0; i < nodes.size(); i++) delete nodes.get(i);
    for (long int i = 0; i < operands.size(); i++) delete operands.get(i);
    for (long int i = 0; i < leaves.size(); i++) delete leaves.get(i);
}

void CsgBody::discardRegionGrid()
{
    delete regionGrid;
    regionGrid = nullptr;
    regionLevels = 0;
}

CsgBodyEvaluator CsgBody::getEvaluator() const { return evaluator; }
double CsgBody::getMembershipTolerance() const { return membershipTolerance; }

bool CsgBody::setMembershipTolerance(double tolerance)
{
    if (!java::Double::isFinite(tolerance) || tolerance < 0) return false;
    membershipTolerance = tolerance;
    markModified();
    return true;
}

long int CsgBody::addNode(long int parentNode, CsgOperation operation)
{
    if (parentNode < 0 || parentNode >= nodes.size()) return -1;
    discardRegionGrid();
    /// OWN: handed to list `nodes`, deleted in this function.
    CsgTree* node = new CsgTree(operation);
    if (!nodes.add(node)) { delete node; return -1; }
    if (!nodes.get(parentNode)->addOperand(*node)) {
        nodes.remove(nodes.size() - 1);
        delete node;
        return -1;
    }
    markModified();
    return nodes.size() - 1;
}

bool CsgBody::addLeaf(long int parentNode, SimpleBody* leaf)
{
    if (leaf == nullptr) return false;
    discardRegionGrid();
    if (parentNode < 0 || parentNode >= nodes.size() || !leaves.add(leaf)) { delete leaf; return false; }
    /// OWN: handed to list `operands`, deleted in this function.
    CsgBodyOperand* operand = new CsgBodyOperand(*leaf);
    if (!operands.add(operand)) { delete operand; return false; }
    if (!nodes.get(parentNode)->addOperand(*operand)) return false;
    markModified();
    return true;
}

long int CsgBody::getNodeCount() const { return nodes.size(); }
long int CsgBody::getLeafCount() const { return leaves.size(); }
const SimpleBody* CsgBody::getLeaf(long int index) const
{ return index < 0 || index >= leaves.size() ? nullptr : leaves.get(index); }
const CsgExpression& CsgBody::getExpression() const { return *nodes.get(0); }

int CsgBody::getNumberOfAppearances() const
{
    int n = 1;
    for (long int i = 0; i < leaves.size(); i++) n += leaves.get(i)->getNumberOfAppearances();
    return n;
}

SurfaceAppearance CsgBody::getAppearance(int index) const
{
    const SurfaceAppearance own = SimpleBody::getAppearance(0);
    int first = 1;
    for (long int i = 0; i < leaves.size() && index >= first; i++) {
        const int count = leaves.get(i)->getNumberOfAppearances();
        if (index < first + count) return leaves.get(i)->getAppearance(index - first).completedWith(own);
        first += count;
    }
    return own;
}

bool CsgBody::toLocalRay(const Ray& ray, Ray& result, Matrix4x4d& forward, Matrix4x4d& inverse) const
{
    if (queryAffinePlacement(forward, inverse) != AffinePlacementStatus::Valid) return false;
    const Vector3Dd origin = inverse.multiply(ray.getOrigin());
    const Vector3Dd direction = inverse.withoutTranslation().multiply(ray.getDirection());
    if (!java::Double::isFinite(origin.x()) || !java::Double::isFinite(origin.y()) ||
        !java::Double::isFinite(origin.z()) || !java::Double::isFinite(direction.x()) ||
        !java::Double::isFinite(direction.y()) || !java::Double::isFinite(direction.z()) ||
        (direction.x() == 0 && direction.y() == 0 && direction.z() == 0)) return false;
    result = Ray::fromAffine(origin, direction, ray.getT());
    return true;
}

// Slab test against the conservative solid bounds; unknown bounds never cull.
bool CsgBody::isLocallyMissed(const Ray& localRay) const
{
    GeometryBounds bounds;
    CsgSolidBounds::query(getExpression(), bounds);
    if (bounds.getKind() == GeometryBounds::Kind::Empty) return true;
    if (bounds.getKind() != GeometryBounds::Kind::Finite) return false;
    double low = 0, high = java::Double::POSITIVE_INFINITY;
    for (int axis = 0; axis < 3; axis++) {
        const double o = axis == 0 ? localRay.getOrigin().x() : axis == 1 ? localRay.getOrigin().y() : localRay.getOrigin().z();
        const double d = axis == 0 ? localRay.getDirection().x() : axis == 1 ? localRay.getDirection().y() : localRay.getDirection().z();
        const double minimum = axis == 0 ? bounds.getMinimum().x() : axis == 1 ? bounds.getMinimum().y() : bounds.getMinimum().z();
        const double maximum = axis == 0 ? bounds.getMaximum().x() : axis == 1 ? bounds.getMaximum().y() : bounds.getMaximum().z();
        if (d == 0) {
            if (o < minimum || o > maximum) return true;
            continue;
        }
        double a = (minimum - o) / d, b = (maximum - o) / d;
        if (a > b) { const double swap = a; a = b; b = swap; }
        if (a > low) low = a;
        if (b < high) high = b;
        if (low > high) return true;
    }
    return false;
}

// With firstVisible, the first boundary beyond VSDK::EPSILON; otherwise the
// boundary nearest to t. Boundaries are copied with their orientation.
bool CsgBody::findBoundary(const Ray& localRay, bool firstVisible, double t, RayBoundary& result) const
{
    if (isLocallyMissed(localRay)) return false;
    const RayCrossingQuery query(0.0, java::Double::POSITIVE_INFINITY);
    long int selected = -1;
    double bestDistance = java::Double::POSITIVE_INFINITY;
    if (evaluator == CsgBodyEvaluator::ROTH) {
        CsgRayClassification classification;
        if (CsgRothRayClassifier::classify(getExpression(), localRay, query, classification) !=
            RaySolidQueryStatus::Supported) return false;
        const java::ArrayList<RayBoundary>& boundaries = classification.getSolid().getBoundaries();
        for (long int i = 0; i < boundaries.size(); i++) {
            const double candidate = boundaries.get(i).getT();
            if (firstVisible) { if (candidate > VSDK::EPSILON) { selected = i; break; } }
            else if (std::fabs(candidate - t) < bestDistance) { bestDistance = std::fabs(candidate - t); selected = i; }
        }
        if (selected < 0) return false;
        result = boundaries.get(selected);
        return true;
    }
    CsgRaySurfaceEvents events;
    if (CsgCrossingMembershipFilter::select(getExpression(), localRay, query, membershipTolerance, events) !=
        RaySolidQueryStatus::Supported) return false;
    for (long int i = 0; i < events.size(); i++) {
        const double candidate = events.getT(i);
        if (firstVisible) { if (candidate > VSDK::EPSILON) { selected = i; break; } }
        else if (std::fabs(candidate - t) < bestDistance) { bestDistance = std::fabs(candidate - t); selected = i; }
    }
    if (selected < 0) return false;
    /// BORROW: result of `CsgRaySurfaceEvents::get`; valid in this function; never deleted here.
    const CsgRayEventReference* referenceRef = events.get(selected);
    /// BORROW: result of `CsgRayLeafBatch::get`; valid in this function; never deleted here.
    const CsgRayLeaf* leafRef = referenceRef ? events.getLeaves().get(referenceRef->getLeafIndex()) : nullptr;
    if (!leafRef || referenceRef->getBoundaryIndex() < 0 ||
        referenceRef->getBoundaryIndex() >= leafRef->getClassification().getBoundaries().size()) return false;
    result = leafRef->getClassification().getBoundaries().get(referenceRef->getBoundaryIndex());
    return true;
}

// The leaf body is the innermost instance of the boundary provenance.
// Returns its index, or -1.
long int CsgBody::findLeaf(const RayBoundary& boundary) const
{
    RayInstanceStep step;
    if (!boundary.getInstance(0, step)) return -1;
    for (long int i = 0; i < leaves.size(); i++) {
        if (static_cast<const Entity*>(leaves.get(i)) == step.getInstance()) return i;
    }
    return -1;
}

bool CsgBody::doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef,
    RayQueryWorkspace*) const
{
    return doIntersectionFirstHit(inOutRay, outHitRef);
}

bool CsgBody::doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef) const
{
    Ray localRay;
    Matrix4x4d forward, inverse;
    RayBoundary boundary;
    if (!toLocalRay(inOutRay, localRay, forward, inverse) ||
        !findBoundary(localRay, true, 0.0, boundary)) return false;
    const double t = boundary.getT();
    if (outHitRef) {
        if (outHitRef->shouldStoreRay() || outHitRef->needsAnySurfaceData()) {
            const Ray worldRay = inOutRay.withT(t);
            outHitRef->setRay(worldRay);
            if (outHitRef->needsAnySurfaceData()) doExtraInformation(worldRay, t, outHitRef);
        }
        else outHitRef->setHitDistance(t);
    }
    return true;
}

void CsgBody::doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const
{
    Ray localRay;
    Matrix4x4d forward, inverse;
    RayBoundary boundary;
    if (!toLocalRay(inRay, localRay, forward, inverse) ||
        !findBoundary(localRay, false, inT, boundary)) return;
    const long int leafIndex = findLeaf(boundary);
    if (leafIndex < 0) return;
    /// BORROW: element of `leaves`; valid in this function; never deleted here.
    const SimpleBody* leafRef = leaves.get(leafIndex);
    // Leaf bodies read the ray stored in the hit, so it carries the local ray.
    const Ray leafRay = localRay.withT(inT);
    outDataRef->setRay(leafRay);
    leafRef->doExtraInformation(leafRay, inT, outDataRef);
    if (outDataRef->needsNormal()) {
        Vector3Dd n = outDataRef->getNormal();
        if (boundary.isNormalReversed()) n = Vector3Dd(-n.x(), -n.y(), -n.z());
        outDataRef->setNormal(Vector3Dd(
            inverse.get(0,0)*n.x()+inverse.get(1,0)*n.y()+inverse.get(2,0)*n.z(),
            inverse.get(0,1)*n.x()+inverse.get(1,1)*n.y()+inverse.get(2,1)*n.z(),
            inverse.get(0,2)*n.x()+inverse.get(1,2)*n.y()+inverse.get(2,2)*n.z()).normalized());
    }
    if (outDataRef->needsPoint()) outDataRef->setPoint(forward.multiply(outDataRef->getPoint()));
    if (outDataRef->needsTangent()) outDataRef->setTangent(forward.withoutTranslation().multiply(outDataRef->getTangent()).normalized());
    int firstMaterialIndex = 1;
    for (long int i = 0; i < leafIndex; i++) firstMaterialIndex += leaves.get(i)->getNumberOfAppearances();
    const int leafMaterialIndex = outDataRef->getMaterialIndex() > 0 ? outDataRef->getMaterialIndex() : 0;
    outDataRef->setMaterialIndex(firstMaterialIndex + leafMaterialIndex);
    outDataRef->setRay(inRay.withT(inT));
}

RaySolidQueryStatus CsgBody::classifyRay(const Ray& ray, const RayCrossingQuery& query,
    RaySolidClassification& result) const
{
    result.clear();
    Ray localRay;
    Matrix4x4d forward, inverse;
    if (!toLocalRay(ray, localRay, forward, inverse)) return RaySolidQueryStatus::Indeterminate;
    CsgRayClassification classification;
    const RaySolidQueryStatus status =
        CsgRothRayClassifier::classify(getExpression(), localRay, query, classification);
    if (status != RaySolidQueryStatus::Supported) return status;
    result = classification.getSolid();
    const RayInstanceStep step(this, forward, inverse);
    for (long int i = 0; i < result.getBoundaries().size(); i++) {
        if (!result.getBoundaries().get(i).appendInstance(step)) {
            result.clear();
            return RaySolidQueryStatus::Indeterminate;
        }
    }
    return status;
}

void CsgBody::getSolidWorldBounds(GeometryBounds& result) const
{
    GeometryBounds local;
    CsgSolidBounds::query(getExpression(), local);
    Matrix4x4d forward, inverse;
    if (queryAffinePlacement(forward, inverse) != AffinePlacementStatus::Valid) { result.setIndeterminate(); return; }
    result = local.transformed(forward);
}

void CsgBody::getWorldBounds(GeometryBounds& result) const { getSolidWorldBounds(result); }

GeometryContainment CsgBody::classifyPointCertified(const Vector3Dd& point, double distanceTolerance) const
{
    Matrix4x4d forward, inverse;
    const AffinePlacementStatus placement = queryAffinePlacement(forward, inverse);
    if (placement == AffinePlacementStatus::Invalid) return GeometryContainment::InvalidInput;
    if (placement == AffinePlacementStatus::Unsupported) return GeometryContainment::Unsupported;
    if (placement == AffinePlacementStatus::Indeterminate) return GeometryContainment::Indeterminate;
    CsgPlacedExpression placed(getExpression());
    if (placed.setAffinePlacement(forward, inverse) != AffinePlacementStatus::Valid)
        return GeometryContainment::Indeterminate;
    return CsgCrossingMembershipFilter::classifyOperand(placed, point, distanceTolerance);
}

SignedDistanceQuality CsgBody::getLocalSignedDistanceQuality() const { return nodes.get(0)->getSignedDistanceQuality(); }
double CsgBody::localSignedDistance(const Vector3Dd& point) const
{
    return regionGrid != nullptr ? regionGrid->signedDistance(point) : nodes.get(0)->signedDistance(point);
}
double CsgBody::getSignedDistanceSpread() const { return nodes.get(0)->getSignedDistanceSpread(); }
bool CsgBody::isLocalSignedDistanceConvex() const { return nodes.get(0)->isSignedDistanceConvex(); }
double CsgBody::localSignedAdvance(const Ray& ray, double t, double length) const
{
    return regionGrid != nullptr ? regionGrid->signedAdvance(ray, t, length) :
        nodes.get(0)->signedAdvance(ray, t, length);
}

void CsgBody::prepareSignedDistance(int csgRegionLevels)
{
    if (csgRegionLevels == regionLevels) return;
    discardRegionGrid();
    if (csgRegionLevels > 0) {
        GeometryBounds bounds;
        CsgSolidBounds::query(getExpression(), bounds);
        regionGrid = CsgRegionGrid::create(getExpression(), bounds, csgRegionLevels);
        regionLevels = csgRegionLevels;
    }
}
