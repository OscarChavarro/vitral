#include "vsdk/toolkit/environment/scene/SceneSolid.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSolidEquivalence.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"

CsgBodyOperand::CsgBodyOperand(const SceneSolid& value) : body(value) {}
const Geometry* CsgBodyOperand::getGeometry() const { return body.getGeometry(); }
Matrix4x4d CsgBodyOperand::getAffinePlacement() const { return body.getAffinePlacement(); }

AffinePlacementStatus CsgBodyOperand::queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const
{ return body.queryAffinePlacement(forward, inverse); }

GeometryContainment CsgBodyOperand::classifyPointCertified(const Vector3Dd& point, double tolerance) const
{ return body.classifyPointCertified(point, tolerance); }

void CsgBodyOperand::getSolidBounds(GeometryBounds& result) const { body.getSolidWorldBounds(result); }

bool CsgBodyOperand::isSameSolid(const CsgOperandView& other) const
{
    /// BORROW: `other`; valid in this function; never deleted here.
    const CsgBodyOperand* bodyOperandRef=dynamic_cast<const CsgBodyOperand*>(&other);
    return bodyOperandRef && CsgSolidEquivalence::same(body,bodyOperandRef->body);
}

RaySolidQueryStatus CsgBodyOperand::classifyRay(const Ray& ray, const RayCrossingQuery& query,
    RaySolidClassification& result) const
{ return body.classifyRay(ray,query,result); }

bool CsgBodyOperand::isStructuralTraversalSafe() const { return body.isStructuralTraversalSafe(); }

bool CsgBodyOperand::queryModificationVersion(long long& version) const
{ version=body.getModificationVersion(); return true; }

SignedDistanceQuality CsgBodyOperand::getSignedDistanceQuality() const { return body.getSignedDistanceQuality(); }
double CsgBodyOperand::signedDistance(const Vector3Dd& point) const { return body.signedDistance(point); }
bool CsgBodyOperand::isSignedDistanceConvex() const { return body.isSignedDistanceConvex(); }
double CsgBodyOperand::getSignedDistanceSpread() const { return body.getSignedDistanceSpread(); }
double CsgBodyOperand::signedAdvance(const Ray& ray, double t, double length) const
{
    return body.signedAdvance(ray, t, length);
}
