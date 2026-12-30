//= References:                                                             =
//= [HART1996a] Hart, John C. "Sphere Tracing: A Geometric Method for the   =
//=     Antialiased Ray Tracing of Implicit Surfaces", The Visual           =
//=     Computer 12, 1996.                                                  =
//=     PDF: doc/references/[HART1996a]_*.pdf                               =

#include <cmath>

#include "vsdk/toolkit/environment/geometry/volume/PlanarDistance.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
const double Arrow::NO_HIT = 1e308;

Arrow::Arrow(double bl, double hl, double br, double hr)
    : baseLength(bl), headLength(hl), baseRadius(br), headRadius(hr) {
    baseCylinder = new Cone(baseRadius, baseRadius, baseLength);
    headCone = new Cone(headRadius, 0, headLength);
    addControlSpecification("double;baseLength;(0, INFINITE)",
        &Arrow::getBaseLength, &Arrow::setBaseLength);
    addControlSpecification("double;headLength;(0, INFINITE)",
        &Arrow::getHeadLength, &Arrow::setHeadLength);
    addControlSpecification("double;baseRadius;(0, INFINITE)",
        &Arrow::getBaseRadius, &Arrow::setBaseRadius);
    addControlSpecification("double;headRadius;(0, INFINITE)",
        &Arrow::getHeadRadius, &Arrow::setHeadRadius);
}

Arrow::~Arrow() {
    delete baseCylinder;
    delete headCone;
}

double Arrow::getBaseLength() const { return baseLength; }
void Arrow::setBaseLength(double val) { baseLength = val; baseCylinder->setHeight(val); }
double Arrow::getHeadLength() const { return headLength; }
void Arrow::setHeadLength(double val) { headLength = val; headCone->setHeight(val); }
double Arrow::getBaseRadius() const { return baseRadius; }
void Arrow::setBaseRadius(double val) { baseRadius = val; baseCylinder->setBottomRadius(val); baseCylinder->setTopRadius(val); }
double Arrow::getHeadRadius() const { return headRadius; }
void Arrow::setHeadRadius(double val) { headRadius = val; headCone->setBottomRadius(val); }

Ray* Arrow::doIntersectionFirstHit(const Ray& inOutRay) const {
    Vector3Dd tr(0,0,-baseLength);
    Ray headRay(inOutRay.getOrigin().add(tr), inOutRay.getDirection());
    Ray baseRay(inOutRay);

    /// OWN: deleted in this function.
    Ray* baseHit = baseCylinder->doIntersectionFirstHit(baseRay);
    /// OWN: deleted in this function.
    Ray* headHit = headCone->doIntersectionFirstHit(headRay);

    /// OWN: returned to the caller.
    Ray* result = nullptr;
    // On a tie the head wins, as in the other methods
    if (baseHit != nullptr && (headHit == nullptr || baseHit->getT() < headHit->getT())) {
        result = new Ray(inOutRay.withT(baseHit->getT()));
    }
    else if (headHit != nullptr) {
        result = new Ray(inOutRay.withT(headHit->getT()));
    }

    if (baseHit) delete baseHit;
    if (headHit) delete headHit;
    return result;
}

bool Arrow::doIntersectionDistanceOnly(const Ray& inRay, RayHit* outHitRef) const {
    Vector3Dd shiftedHeadOrigin(inRay.getOrigin().x(), inRay.getOrigin().y(), inRay.getOrigin().z() - baseLength);
    Ray shiftedHeadRay(shiftedHeadOrigin, inRay.getDirection(), inRay.getT());

    RayHit localHit(RayHit::DETAIL_NONE, false);
    /// BORROW: parameter `outHitRef`, `localHit`; valid in this function; never deleted here.
    RayHit* candidateHitRef = (outHitRef != nullptr) ? outHitRef : &localHit;
    bool shouldStoreRay = (outHitRef != nullptr) ? outHitRef->shouldStoreRay() : false;
    candidateHitRef->setStoreRay(false);

    double baseT = NO_HIT;
    candidateHitRef->resetForDistanceOnly();
    if (baseCylinder->doIntersectionFirstHit(inRay, candidateHitRef)) baseT = candidateHitRef->getHitDistance();

    double headT = NO_HIT;
    candidateHitRef->resetForDistanceOnly();
    if (headCone->doIntersectionFirstHit(shiftedHeadRay, candidateHitRef)) headT = candidateHitRef->getHitDistance();

    double winnerT = (baseT < headT) ? baseT : headT;
    if (winnerT == NO_HIT) return false;

    if (outHitRef != nullptr) {
        if (shouldStoreRay) outHitRef->setRay(inRay.withT(winnerT));
        else outHitRef->setHitDistance(winnerT);
        outHitRef->setStoreRay(shouldStoreRay);
    }
    return true;
}

bool Arrow::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const {
    if (outHitRef == nullptr || !outHitRef->needsAnySurfaceData()) {
        return doIntersectionDistanceOnly(inRay, outHitRef);
    }

    Vector3Dd tr(0,0,-baseLength);
    Ray shiftedHeadRay(inRay.getOrigin().add(tr), inRay.getDirection(), inRay.getT());

    RayHit baseHit(outHitRef->getRequiredDetailMask());
    RayHit headHit(outHitRef->getRequiredDetailMask());
    bool hasBase = baseCylinder->doIntersectionFirstHit(inRay, &baseHit);
    bool hasHead = headCone->doIntersectionFirstHit(shiftedHeadRay, &headHit);
    if (!hasBase && !hasHead) return false;

    double baseT = hasBase ? (baseHit.getRay()!=nullptr ? baseHit.getRay()->getT() : baseHit.getHitDistance()) : NO_HIT;
    double headT = hasHead ? (headHit.getRay()!=nullptr ? headHit.getRay()->getT() : headHit.getHitDistance()) : NO_HIT;

    if (hasBase && (!hasHead || baseT < headT)) {
        outHitRef->clone(baseHit);
        outHitRef->setRay(inRay.withT(baseT));
    }
    else {
        outHitRef->clone(headHit);
        outHitRef->setRay(inRay.withT(headT));
        if (outHitRef->needsPoint()) {
            outHitRef->setPoint(Vector3Dd(outHitRef->getPoint().x(), outHitRef->getPoint().y(), outHitRef->getPoint().z() + baseLength));
        }
    }
    return true;
}

void Arrow::doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const {
    if (outDataRef == nullptr) return;
    // The distance may be that of any surface that the ray crosses: the part
    // is the one that has the point. On a tie the head wins, as in the hits
    const Vector3Dd tr(0,0,-baseLength);
    const Vector3Dd p = inRay.getOrigin().add(inRay.getDirection().multiply(inT));
    if (baseCylinder->distanceToSurface(p) < headCone->distanceToSurface(p.add(tr))) {
        baseCylinder->doExtraInformation(inRay, inT, outDataRef);
        return;
    }
    headCone->doExtraInformation(Ray(inRay.getOrigin().add(tr), inRay.getDirection()), inT, outDataRef);
    outDataRef->setRay(inRay.withT(inT));
    if (outDataRef->needsPoint()) {
        outDataRef->setPoint(Vector3Dd(outDataRef->getPoint().x(), outDataRef->getPoint().y(), outDataRef->getPoint().z() + baseLength));
    }
}

void Arrow::getBounds(GeometryBounds& result) const
{
    const double r = baseRadius > headRadius ? baseRadius : headRadius;
    result.setFinite(Vector3Dd(-r, -r, 0), Vector3Dd(r, r, baseLength + headLength));
}

double* Arrow::getMinMax() const {
    /// OWN: returned to the caller.
    double* m = new double[6];
    double r = baseRadius > headRadius ? baseRadius : headRadius;
    m[0]=-r; m[1]=-r; m[2]=0; m[3]=r; m[4]=r; m[5]=baseLength+headLength;
    return m;
}

PolyhedralBoundedSolid* Arrow::exportToPolyhedralBoundedSolid()
{
    return buildPolyhedralBoundedSolid(
        DEFAULT_CIRCUMFERENCE_DIVISIONS, DEFAULT_HEIGHT_DIVISIONS);
}

PolyhedralBoundedSolid* Arrow::exportToPolyhedralBoundedSolid(
    int circumferenceDivisions, int heightDivisions)
{
    int normalizedCircumferenceDivisions =
        circumferenceDivisions < MIN_CIRCUMFERENCE_DIVISIONS ?
        MIN_CIRCUMFERENCE_DIVISIONS : circumferenceDivisions;
    int normalizedHeightDivisions =
        heightDivisions < MIN_HEIGHT_DIVISIONS ?
        MIN_HEIGHT_DIVISIONS : heightDivisions;

    if ( normalizedCircumferenceDivisions ==
             DEFAULT_CIRCUMFERENCE_DIVISIONS &&
         normalizedHeightDivisions == DEFAULT_HEIGHT_DIVISIONS ) {
        return exportToPolyhedralBoundedSolid();
    }

    return buildPolyhedralBoundedSolid(
        normalizedCircumferenceDivisions, normalizedHeightDivisions);
}

PolyhedralBoundedSolid* Arrow::buildPolyhedralBoundedSolid(
    int nsides, int heightDivisions)
{
    /// OWN: new solid; returned to the caller.
    PolyhedralBoundedSolid* solid =
        PolyhedralBoundedSolidEulerConstructions::createCircularLamina(0.0, 0.0, baseRadius, 0.0, nsides);

    Matrix4x4d transform;
    double cylinderZStep = baseLength / static_cast<double>(heightDivisions);
    for ( int i = 0; i < heightDivisions; ++i ) {
        transform = transform.translation(0.0, 0.0, cylinderZStep);
        PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(solid, solid->findFace(1), transform);
    }

    Matrix4x4d scaleTransform;
    if ( std::abs(headRadius - baseRadius) > VSDK::EPSILON ) {
        // Ring between the cylinder and the base of the head
        double scaleFactor = headRadius / baseRadius;
        scaleTransform = scaleTransform.scale(scaleFactor, scaleFactor, 1.0);
        PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(solid, solid->findFace(1), scaleTransform);
    }

    double prevRadius = headRadius;
    double coneZStep = headLength / static_cast<double>(heightDivisions);
    for ( int i = 1; i < heightDivisions; ++i ) {
        double nextRadius = headRadius *
            (1.0 - (static_cast<double>(i) / static_cast<double>(heightDivisions)));
        double coneScale = std::abs(prevRadius) > VSDK::EPSILON ?
            nextRadius / prevRadius : 0.0;
        transform = transform.translation(0.0, 0.0, coneZStep);
        scaleTransform = scaleTransform.scale(coneScale, coneScale, 1.0);
        PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
            solid, solid->findFace(1), transform.multiply(scaleTransform));
        prevRadius = nextRadius;
    }

    Tube::splitFaceIntoFan(solid, 1,
        Vector3Dd(0.0, 0.0, baseLength + headLength));

    return solid;
}

SignedDistanceQuality Arrow::getSignedDistanceQuality() const
{
    return baseLength > 0 && headLength > 0 && baseRadius > 0 && headRadius > 0 ? SignedDistanceQuality::Exact :
        SignedDistanceQuality::Unsupported;
}

/**
The outline of both parts in the plane of the axis and the point. The minimum
of the distances of the parts would be zero also where they touch, inside the
arrow, and a bound there ([HART1996a], section 2.5).
*/
double Arrow::signedDistance(const Vector3Dd& point) const
{
    const double z = point.z();
    const double rho = java::Math::sqrt(point.x() * point.x() + point.y() * point.y());
    const double tip = baseLength + headLength;
    const double distance = java::Math::min(
        java::Math::min(PlanarDistance::toSegment(rho, z, 0, 0, baseRadius, 0),
            PlanarDistance::toSegment(rho, z, baseRadius, 0, baseRadius, baseLength)),
        java::Math::min(PlanarDistance::toSegment(rho, z, baseRadius, baseLength, headRadius, baseLength),
            PlanarDistance::toSegment(rho, z, headRadius, baseLength, 0, tip)));
    const bool inside = (z > 0 && z <= baseLength && rho < baseRadius) ||
        (z >= baseLength && z < tip && rho < headRadius * (tip - z) / headLength);
    return inside ? -distance : distance;
}
