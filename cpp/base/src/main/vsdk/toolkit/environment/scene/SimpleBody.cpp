#include <typeinfo>
#include <cfloat>
#include <cmath>

#include "java/lang/String.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/media/image/NormalMapTexture.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/SurfaceRayIntersection.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
#include "vsdk/toolkit/environment/scene/AffineToleranceMap.h"
#include "vsdk/toolkit/mathCore/numerics/FloatingInterval.h"
#include "vsdk/toolkit/environment/scene/AffinePlacement.h"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistance.h"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBounds.h"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistance.h"
#include "vsdk/toolkit/environment/scene/InstanceRayCrossingBuffer.h"
SimpleBody::SimpleBody()
    : SceneSolid(), affinePlacement(), explicitAffinePlacement(false), position(0, 0, 0), scale(1, 1, 1), rotation(), rotationInverse(),
      rotationQuaternion(rotation.exportToQuaternion()), rotationInverseQuaternion(rotationInverse.exportToQuaternion()),
      inverseScale(1, 1, 1), hasInvertibleScale(true),
      hasIdentityRotation(true), hasUnitScale(true), hasZeroTranslation(true),
      hasTranslationOnlyTransform(true), hasIdentityTransform(true),
      material(0), materialRef(0), texture(0), textureRef(0), normalMap(0), normalMapRef(0), normalMapRgb(0)
{
}

SimpleBody::~SimpleBody()
{
    delete normalMapRgb;
    delete material;
    delete texture;
    delete normalMap;
}

bool SimpleBody::denotesPlacedGeometry() const { return typeid(*this)==typeid(SimpleBody); }

bool SimpleBody::isIdentityRotation(const Matrix4x4d& matrix)
{
    return
        std::abs(matrix.get(0, 0) - 1.0) <= VSDK::EPSILON &&
        std::abs(matrix.get(0, 1)) <= VSDK::EPSILON &&
        std::abs(matrix.get(0, 2)) <= VSDK::EPSILON &&
        std::abs(matrix.get(1, 0)) <= VSDK::EPSILON &&
        std::abs(matrix.get(1, 1) - 1.0) <= VSDK::EPSILON &&
        std::abs(matrix.get(1, 2)) <= VSDK::EPSILON &&
        std::abs(matrix.get(2, 0)) <= VSDK::EPSILON &&
        std::abs(matrix.get(2, 1)) <= VSDK::EPSILON &&
        std::abs(matrix.get(2, 2) - 1.0) <= VSDK::EPSILON;
}

void SimpleBody::updateTransformFlags()
{
    hasIdentityRotation = isIdentityRotation(rotation);
    hasUnitScale =
        std::abs(scale.x() - 1.0) <= VSDK::EPSILON &&
        std::abs(scale.y() - 1.0) <= VSDK::EPSILON &&
        std::abs(scale.z() - 1.0) <= VSDK::EPSILON;
    hasZeroTranslation =
        std::abs(position.x()) <= VSDK::EPSILON &&
        std::abs(position.y()) <= VSDK::EPSILON &&
        std::abs(position.z()) <= VSDK::EPSILON;
    hasTranslationOnlyTransform = hasIdentityRotation && hasUnitScale;
    hasIdentityTransform = hasTranslationOnlyTransform && hasZeroTranslation;
}

void SimpleBody::updateDecomposedPlacement()
{
    const Matrix4x4d forward = Matrix4x4d().translation(position)
        .multiply(rotation.multiply(Matrix4x4d().scale(scale)));
    const Matrix4x4d inverse = Matrix4x4d().scale(inverseScale)
        .multiply(rotationInverse).multiply(Matrix4x4d().translation(position.multiply(-1)));
    affinePlacement.assign(forward, inverse);
}

Matrix4x4d SimpleBody::getRotation() const {
    if (explicitAffinePlacement) throw java::IllegalStateException("Rotation is not defined for an arbitrary affine placement");
    return rotation;
}
void SimpleBody::setRotation(const Matrix4x4d& r)
{
    if (explicitAffinePlacement) throw java::IllegalStateException("Cannot decompose an arbitrary affine placement");
    Matrix4x4d sanitized = r.withoutTranslation();
    rotationQuaternion = sanitized.exportToQuaternion().normalized();
    rotation = sanitized;
    rotationInverseQuaternion = rotationQuaternion.conjugated();
    rotationInverse = Matrix4x4d().importFromQuaternion(rotationInverseQuaternion);
    updateTransformFlags();
    updateDecomposedPlacement();
    markModified();
}

Matrix4x4d SimpleBody::getRotationInverse() const {
    if (explicitAffinePlacement) throw java::IllegalStateException("Rotation is not defined for an arbitrary affine placement");
    return rotationInverse;
}
void SimpleBody::setRotationInverse(const Matrix4x4d& ri)
{
    if (explicitAffinePlacement) throw java::IllegalStateException("Cannot decompose an arbitrary affine placement");
    Matrix4x4d sanitized = ri.withoutTranslation();
    rotationInverseQuaternion = sanitized.exportToQuaternion().normalized();
    rotationInverse = sanitized;
    rotationQuaternion = rotationInverseQuaternion.conjugated();
    rotation = Matrix4x4d().importFromQuaternion(rotationQuaternion);
    updateTransformFlags();
    updateDecomposedPlacement();
    markModified();
}

SimpleMaterial* SimpleBody::getMaterial() const { return materialRef; }
void SimpleBody::setMaterial(SimpleMaterial* m)
{
    if ( material != m ) {
        delete material;
    }
    material = m;
    materialRef = m;
    markModified();
}

void SimpleBody::setMaterialReference(SimpleMaterial* mRef)
{
    if ( material != mRef ) {
        delete material;
        material = 0;
    }
    materialRef = mRef;
    markModified();
}
Image* SimpleBody::getTexture() const { return textureRef; }
void SimpleBody::setTexture(Image* in)
{
    if ( texture != in ) {
        delete texture;
    }
    texture = in;
    textureRef = in;
    markModified();
}
void SimpleBody::setTextureReference(Image* inRef)
{
    if ( texture != inRef ) {
        delete texture;
        texture = 0;
    }
    textureRef = inRef;
    markModified();
}
NormalMap* SimpleBody::getNormalMap() const { return normalMapRef; }
RGBImageUncompressed* SimpleBody::getNormalMapRgb() const { return normalMapRgb; }

void SimpleBody::setNormalMap(NormalMap* in)
{
    if ( normalMap != in ) {
        delete normalMap;
    }
    normalMap = in;
    normalMapRef = in;
    delete normalMapRgb;
    normalMapRgb = in ? new NormalMapTexture(*in) : 0;
    markModified();
}
void SimpleBody::setNormalMapReference(NormalMap* inRef)
{
    if ( normalMap != inRef ) {
        delete normalMap;
        normalMap = 0;
    }
    normalMapRef = inRef;
    delete normalMapRgb;
    normalMapRgb = inRef ? new NormalMapTexture(*inRef) : 0;
    markModified();
}

Vector3Dd SimpleBody::getPosition() const {
    return explicitAffinePlacement ? affinePlacement.getForward().extractTranslation() : position;
}
void SimpleBody::setPosition(const Vector3Dd& p) {
    if (explicitAffinePlacement) {
        const Matrix4x4d forward = affinePlacement.getForward().withTranslation(p);
        const Vector3Dd inverseTranslation = affinePlacement.getInverse().withoutTranslation().multiply(p).multiply(-1);
        const Matrix4x4d inverse = affinePlacement.getInverse().withTranslation(inverseTranslation);
        AffinePlacement candidate;
        if (candidate.assign(forward,inverse) != AffinePlacementStatus::Valid)
            throw java::IllegalStateException("Invalid affine translation");
        affinePlacement = candidate;
        markModified();
        return;
    }
    position = p; updateTransformFlags(); updateDecomposedPlacement(); markModified();
}
Vector3Dd SimpleBody::getScale() const {
    if (explicitAffinePlacement) throw java::IllegalStateException("Scale is not defined for an arbitrary affine placement");
    return scale;
}
Matrix4x4d SimpleBody::getTransformationMatrix() const { return affinePlacement.getForward(); }
Matrix4x4d SimpleBody::getAffinePlacement() const { return affinePlacement.getForward(); }
AffinePlacementStatus SimpleBody::setAffinePlacement(const Matrix4x4d& forward, const Matrix4x4d& inverse)
{
    AffinePlacement candidate;
    const AffinePlacementStatus status = candidate.assign(forward,inverse);
    if (status != AffinePlacementStatus::Valid) return status;
    affinePlacement = candidate;
    explicitAffinePlacement = true;
    markModified();
    return status;
}

void SimpleBody::resetAffinePlacement()
{
    explicitAffinePlacement = false;
    position = Vector3Dd(); scale = Vector3Dd(1,1,1); inverseScale = Vector3Dd(1,1,1);
    rotation = Matrix4x4d::identityMatrix(); rotationInverse = rotation;
    rotationQuaternion = rotation.exportToQuaternion(); rotationInverseQuaternion = rotationQuaternion;
    hasInvertibleScale = true;
    updateTransformFlags(); updateDecomposedPlacement(); markModified();
}

void SimpleBody::setScale(const Vector3Dd& s)
{
    if (explicitAffinePlacement) throw java::IllegalStateException("Cannot decompose an arbitrary affine placement");
    scale = s;
    hasInvertibleScale =
        std::abs(scale.x()) > VSDK::EPSILON &&
        std::abs(scale.y()) > VSDK::EPSILON &&
        std::abs(scale.z()) > VSDK::EPSILON;

    if ( hasInvertibleScale ) {
        inverseScale = Vector3Dd(1.0 / scale.x(), 1.0 / scale.y(), 1.0 / scale.z());
    }
    else {
        inverseScale = Vector3Dd();
    }
    updateTransformFlags();
    updateDecomposedPlacement();
    markModified();
}

Vector3Dd SimpleBody::transformNormalToWorld(const Vector3Dd& normal) const
{
    if (explicitAffinePlacement) {
        const Matrix4x4d inverse = affinePlacement.getInverse();
        return normalizeIfPossible(Vector3Dd(
            inverse.get(0,0)*normal.x()+inverse.get(1,0)*normal.y()+inverse.get(2,0)*normal.z(),
            inverse.get(0,1)*normal.x()+inverse.get(1,1)*normal.y()+inverse.get(2,1)*normal.z(),
            inverse.get(0,2)*normal.x()+inverse.get(1,2)*normal.y()+inverse.get(2,2)*normal.z()));
    }
    Vector3Dd scaledNormal = scaleComponents(normal, inverseScale);
    return normalizeIfPossible(rotationQuaternion.rotate(scaledNormal));
}

Ray* SimpleBody::doIntersectionFirstHit(const Ray& inRay) const
{
    RayHit hit;
    if ( !doIntersectionFirstHit(inRay, &hit) || hit.getRay() == 0 ) {
        return 0;
    }
    return new Ray(*hit.getRay());
}

bool SimpleBody::queryTranslatedSphere(double* centerAndRadiusRef) const
{
    // A subclass may answer the ray queries in another way
    if ( typeid(*this) != typeid(SimpleBody) || geometry == 0 || explicitAffinePlacement || !hasInvertibleScale ||
         !hasTranslationOnlyTransform || !hasSphereGeometry() ) {
        return false;
    }
    centerAndRadiusRef[0] = position.x();
    centerAndRadiusRef[1] = position.y();
    centerAndRadiusRef[2] = position.z();
    centerAndRadiusRef[3] = static_cast<const Sphere*>(geometry)->getRadius();
    return true;
}

bool SimpleBody::doIntersectionWithTranslationOnlySphereFastPath(const Ray& inOutRay, RayHit* outHitRef) const
{
    /// BORROW: `geometry`; valid in this function; never deleted here.
    const Sphere* sphereRef = static_cast<const Sphere*>(geometry);
    double t, farT;
    if (Sphere::intersectionRoots(inOutRay.getOrigin().subtract(position),
            inOutRay.getDirection(), sphereRef->getRadius(),
            RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), t, farT) == 0) {
        return false;
    }

    if ( outHitRef != 0 ) {
        if ( outHitRef->shouldStoreRay() ) {
            outHitRef->setRay(inOutRay.withT(t));
        }
        else {
            outHitRef->setHitDistance(t);
        }
    }
    return true;
}

bool SimpleBody::doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef) const
{
    return doIntersectionFirstHit(inOutRay, outHitRef, nullptr);
}

bool SimpleBody::doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef,
    RayQueryWorkspace* workspaceRef) const
{
    if ( geometry == 0 || (!explicitAffinePlacement && !hasInvertibleScale) ) {
        return false;
    }
    if (explicitAffinePlacement) return doIntersectionWithAffinePlacement(inOutRay, outHitRef, workspaceRef);

    const int requestedDetailMask = outHitRef != 0 ? outHitRef->getRequiredDetailMask() : RayHit::DETAIL_NONE;

    if ( hasTranslationOnlyTransform && requestedDetailMask == RayHit::DETAIL_NONE && hasSphereGeometry() ) {
        return doIntersectionWithTranslationOnlySphereFastPath(inOutRay, outHitRef);
    }

    if ( hasIdentityTransform ) {
        if ( !SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), inOutRay, outHitRef, workspaceRef) ) {
            return false;
        }
        if ( requestedDetailMask != RayHit::DETAIL_NONE ) {
            outHitRef->setObjectPoint(outHitRef->getPoint());
            outHitRef->setMaterialIndex(0);
        }
        return true;
    }

    if ( hasTranslationOnlyTransform ) {
        return doIntersectionWithTranslationOnly(inOutRay, outHitRef, requestedDetailMask, workspaceRef);
    }

    Vector3Dd translatedOrigin = inOutRay.getOrigin().subtract(position);
    Vector3Dd rotatedOrigin = rotationInverseQuaternion.rotate(translatedOrigin);
    Vector3Dd localOrigin(
        rotatedOrigin.x() * inverseScale.x(),
        rotatedOrigin.y() * inverseScale.y(),
        rotatedOrigin.z() * inverseScale.z());

    Vector3Dd rotatedDirection = rotationInverseQuaternion.rotate(inOutRay.getDirection());
    Vector3Dd localDirection(
        rotatedDirection.x() * inverseScale.x(),
        rotatedDirection.y() * inverseScale.y(),
        rotatedDirection.z() * inverseScale.z());
    const double localDirectionLength = localDirection.length();
    if ( localDirectionLength <= VSDK::EPSILON ) {
        return false;
    }
    localDirection = localDirection.multiply(1.0 / localDirectionLength);

    double localRayT = inOutRay.getT();
    if ( localRayT >= DBL_MAX / localDirectionLength ) {
        localRayT = DBL_MAX;
    }
    else {
        localRayT *= localDirectionLength;
    }

    Ray localRay(localOrigin, localDirection, localRayT);
    const bool requestedStoreRay = outHitRef != 0 ? outHitRef->shouldStoreRay() : false;

    if ( outHitRef != 0 ) {
        outHitRef->setStoreRay(false);
        outHitRef->resetForDistanceOnly();
        if ( !SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, outHitRef, workspaceRef) ) {
            outHitRef->setStoreRay(requestedStoreRay);
            outHitRef->setRequiredDetailMask(requestedDetailMask);
            return false;
        }
    }
    else {
        RayHit localHitStorage;
        localHitStorage.setStoreRay(false);
        localHitStorage.resetForDistanceOnly();
        if ( !SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, &localHitStorage, workspaceRef) ) {
            return false;
        }
    }

    if ( outHitRef != 0 ) {
        double localHitT;
        if ( outHitRef->getRay() != 0 ) {
            localHitT = outHitRef->getRay()->getT();
        }
        else if ( outHitRef->hasHitDistance() ) {
            localHitT = outHitRef->getHitDistance();
        }
        else {
            return false;
        }

        double worldT = localHitT / localDirectionLength;

        outHitRef->setStoreRay(requestedStoreRay);
        outHitRef->setRequiredDetailMask(requestedDetailMask);
        if ( requestedStoreRay || requestedDetailMask != RayHit::DETAIL_NONE ) {
            Ray worldRay = inOutRay.withT(worldT);
            outHitRef->setRay(worldRay);
            if ( requestedDetailMask != RayHit::DETAIL_NONE ) {
                doExtraInformation(worldRay, worldT, outHitRef);
            }
        }
        else {
            outHitRef->setHitDistance(worldT);
        }
    }
    return true;
}

bool SimpleBody::doIntersectionWithAffinePlacement(const Ray& ray, RayHit* outHitRef,
    RayQueryWorkspace* workspaceRef) const
{
    const Matrix4x4d& inverse = affinePlacement.getInverse();
    const Vector3Dd origin = inverse.multiply(ray.getOrigin());
    const Vector3Dd direction = inverse.withoutTranslation().multiply(ray.getDirection());
    const double length = direction.length();
    if (!java::Double::isFinite(length) || length <= VSDK::EPSILON) return false;
    double localT = ray.getT();
    if (localT >= DBL_MAX / length) localT = DBL_MAX; else localT *= length;
    const Ray localRay(origin, direction, localT);
    RayHit localHit(RayHit::DETAIL_NONE, false);
    if (!SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, &localHit, workspaceRef)) return false;
    const double distance = localHit.getRay() ? localHit.getRay()->getT() : localHit.getHitDistance();
    if (!localHit.getRay() && !localHit.hasHitDistance()) return false;
    const double worldT = distance / length;
    if (!java::Double::isFinite(worldT)) return false;
    if (outHitRef) {
        outHitRef->setMeshIndex(localHit.getMeshIndex());
        outHitRef->setTriangleIndex(localHit.getTriangleIndex());
        if (outHitRef->shouldStoreRay() || outHitRef->needsAnySurfaceData()) {
            const Ray worldRay = ray.withT(worldT);
            outHitRef->setRay(worldRay);
            if (outHitRef->needsAnySurfaceData()) doExtraInformationWithAffinePlacement(worldRay, worldT, outHitRef);
        } else outHitRef->setHitDistance(worldT);
    }
    return true;
}

void SimpleBody::doExtraInformationWithAffinePlacement(const Ray& ray, double t, RayHit* hitRef,
    bool ofSignedDistance) const
{
    const Matrix4x4d& forward = affinePlacement.getForward();
    const Matrix4x4d& inverse = affinePlacement.getInverse();
    const Vector3Dd origin = inverse.multiply(ray.getOrigin());
    const Vector3Dd rawDirection = inverse.withoutTranslation().multiply(ray.getDirection());
    const double length = rawDirection.length();
    if (!java::Double::isFinite(length) || length <= VSDK::EPSILON) return;
    const Ray localRay(origin, rawDirection, t*length);
    if (ofSignedDistance) geometry->doSignedDistanceInformation(localRay, t*length, hitRef);
    else geometry->doExtraInformation(localRay, t*length, hitRef);
    if (hitRef->needsPoint()) {
        hitRef->setObjectPoint(hitRef->getPoint());
        hitRef->setPoint(forward.multiply(hitRef->getPoint()));
    }
    if (hitRef->needsNormal()) {
        const Vector3Dd n = hitRef->getNormal();
        hitRef->setNormal(Vector3Dd(
            inverse.get(0,0)*n.x()+inverse.get(1,0)*n.y()+inverse.get(2,0)*n.z(),
            inverse.get(0,1)*n.x()+inverse.get(1,1)*n.y()+inverse.get(2,1)*n.z(),
            inverse.get(0,2)*n.x()+inverse.get(1,2)*n.y()+inverse.get(2,2)*n.z()).normalized());
    }
    if (hitRef->needsTangent()) hitRef->setTangent(forward.withoutTranslation().multiply(hitRef->getTangent()).normalized());
    hitRef->setMaterialIndex(0);
    hitRef->setRay(ray.withT(t));
}

bool SimpleBody::doIntersectionWithTranslationOnly(
    const Ray& inOutRay,
    RayHit* outHitRef,
    int requiredDetailMask,
    RayQueryWorkspace* workspaceRef) const
{
    Ray localRay = inOutRay.withOrigin(inOutRay.getOrigin().subtract(position));

    RayHit localHitStorage;
    /// BORROW: parameter `outHitRef`, `localHitStorage`; valid in this function; never deleted
    /// here.
    RayHit* hitRef = outHitRef != 0 ? outHitRef : &localHitStorage;

    if ( requiredDetailMask == RayHit::DETAIL_NONE ) {
        hitRef->resetForDistanceOnly();
    }
    else {
        hitRef->reset(requiredDetailMask);
    }

    if ( !SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, hitRef, workspaceRef) ) {
        return false;
    }

    double localHitT;
    if ( hitRef->getRay() != 0 ) {
        localHitT = hitRef->getRay()->getT();
    }
    else if ( hitRef->hasHitDistance() ) {
        localHitT = hitRef->getHitDistance();
    }
    else {
        return false;
    }

    if ( outHitRef != 0 ) {
        if ( outHitRef->shouldStoreRay() || outHitRef->needsAnySurfaceData() ) {
            outHitRef->setRay(inOutRay.withT(localHitT));
        }
        else {
            outHitRef->setHitDistance(localHitT);
        }
        if ( outHitRef->needsPoint() ) {
            outHitRef->setObjectPoint(hitRef->getPoint());
            outHitRef->setPoint(hitRef->getPoint().add(position));
        }
        if ( outHitRef->needsNormal() ) {
            outHitRef->setNormal(hitRef->getNormal());
        }
        if ( outHitRef->needsTextureCoordinates() ) {
            outHitRef->setU(hitRef->getU());
            outHitRef->setV(hitRef->getV());
        }
        if ( outHitRef->needsTangent() ) {
            outHitRef->setTangent(hitRef->getTangent());
        }
        outHitRef->setMaterialIndex(0);
    }

    return true;
}

int SimpleBody::computeQuantitativeInvisibility(
    const Vector3Dd& origin,
    const Vector3Dd& p) const
{
    if ( geometry == 0 || (!explicitAffinePlacement && !hasInvertibleScale) ) {
        return 0;
    }
    if (explicitAffinePlacement) return geometry->computeQuantitativeInvisibility(
        affinePlacement.getInverse().multiply(origin), affinePlacement.getInverse().multiply(p));

    Vector3Dd translatedOrigin = origin.subtract(position);
    Vector3Dd rotatedOrigin = rotationInverseQuaternion.rotate(translatedOrigin);
    Vector3Dd myOrigin(
        rotatedOrigin.x() * inverseScale.x(),
        rotatedOrigin.y() * inverseScale.y(),
        rotatedOrigin.z() * inverseScale.z());

    Vector3Dd translatedPoint = p.subtract(position);
    Vector3Dd rotatedPoint = rotationInverseQuaternion.rotate(translatedPoint);
    Vector3Dd myPoint(
        rotatedPoint.x() * inverseScale.x(),
        rotatedPoint.y() * inverseScale.y(),
        rotatedPoint.z() * inverseScale.z());

    return geometry->computeQuantitativeInvisibility(myOrigin, myPoint);
}

void SimpleBody::doExtraInformation(const Ray&, double, RayHit* outDataRef) const
{
    fillSurfaceInformation(outDataRef, false);
}

void SimpleBody::doSignedDistanceInformation(const Ray& ray, double t, RayHit* outDataRef) const
{
    if ( denotesPlacedGeometry() ) {
        fillSurfaceInformation(outDataRef, true);
    }
    else {
        doExtraInformation(ray, t, outDataRef);
    }
}

void SimpleBody::fillSurfaceInformation(RayHit* outDataRef, bool ofSignedDistance) const
{
    if ( outDataRef == 0 || geometry == 0 || (!explicitAffinePlacement && !hasInvertibleScale) ) return;
    if (explicitAffinePlacement) {
        if (outDataRef->getRay()) doExtraInformationWithAffinePlacement(*outDataRef->getRay(), outDataRef->getRay()->getT(), outDataRef,
            ofSignedDistance);
        return;
    }

    /// BORROW: result of `RayHit::getRay`; valid in this function; never deleted here.
    const Ray* worldRayPtrRef = outDataRef->getRay();
    if ( worldRayPtrRef == 0 ) {
        outDataRef->setMaterialIndex(0);
        return;
    }

    const Ray worldRay = *worldRayPtrRef;
    const double worldT = worldRay.getT();

    Vector3Dd translatedOrigin = worldRay.getOrigin().subtract(position);
    Vector3Dd rotatedOrigin = rotationInverseQuaternion.rotate(translatedOrigin);
    Vector3Dd localOrigin(
        rotatedOrigin.x() * inverseScale.x(),
        rotatedOrigin.y() * inverseScale.y(),
        rotatedOrigin.z() * inverseScale.z());

    Vector3Dd rotatedDirection = rotationInverseQuaternion.rotate(worldRay.getDirection());
    Vector3Dd localDirection(
        rotatedDirection.x() * inverseScale.x(),
        rotatedDirection.y() * inverseScale.y(),
        rotatedDirection.z() * inverseScale.z());
    double localDirLength = localDirection.length();
    if ( localDirLength <= VSDK::EPSILON ) {
        outDataRef->setMaterialIndex(0);
        return;
    }
    localDirection = localDirection.multiply(1.0 / localDirLength);
    double localT = worldT * localDirLength;
    Ray localRay(localOrigin, localDirection, localT);

    if ( ofSignedDistance ) {
        geometry->doSignedDistanceInformation(localRay, localT, outDataRef);
    }
    else {
        geometry->doExtraInformation(localRay, localT, outDataRef);
    }

    if ( outDataRef->needsPoint() ) {
        outDataRef->setObjectPoint(outDataRef->getPoint());
        Vector3Dd worldPoint = rotation.multiply(Vector3Dd(
            outDataRef->getPoint().x() * scale.x(),
            outDataRef->getPoint().y() * scale.y(),
            outDataRef->getPoint().z() * scale.z())).add(position);
        outDataRef->setPoint(worldPoint);
    }

    if ( outDataRef->needsNormal() ) {
        Vector3Dd worldNormal = rotation.multiply(Vector3Dd(
            outDataRef->getNormal().x() * inverseScale.x(),
            outDataRef->getNormal().y() * inverseScale.y(),
            outDataRef->getNormal().z() * inverseScale.z())).normalized();
        outDataRef->setNormal(worldNormal);
    }

    if ( outDataRef->needsTangent() ) {
        Vector3Dd worldTangent = rotation.multiply(Vector3Dd(
            outDataRef->getTangent().x() * scale.x(),
            outDataRef->getTangent().y() * scale.y(),
            outDataRef->getTangent().z() * scale.z())).normalized();
        outDataRef->setTangent(worldTangent);
    }

    outDataRef->setMaterialIndex(0);
    outDataRef->setRay(worldRay.withT(worldT));
}

Material* SimpleBody::getSurfaceMaterial() const { return materialRef; }

int SimpleBody::getNumberOfAppearances() const { return 1; }

SurfaceAppearance SimpleBody::getAppearance(int) const { return SurfaceAppearance(materialRef, textureRef, normalMapRef); }


SimpleBody::QueryPlacementStatus SimpleBody::queryPlacementStatus() const
{
    if (!java::Double::isFinite(position.x()) || !java::Double::isFinite(position.y()) ||
        !java::Double::isFinite(position.z()) || !java::Double::isFinite(scale.x()) ||
        !java::Double::isFinite(scale.y()) || !java::Double::isFinite(scale.z()) ||
        scale.x() == 0 || scale.y() == 0 || scale.z() == 0) return QueryPlacementStatus::Invalid;
    if (!hasInvertibleScale) return QueryPlacementStatus::Indeterminate;
    // This scene type promises a decomposed rotation, not a general affine matrix.
    // Reject non-orthogonal or inconsistent matrices rather than silently using
    // the quaternion-derived inverse as if it were the inverse of a shear.
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            double product = 0, orthogonal = 0;
            for (int k = 0; k < 3; k++) {
                const double a = rotation.get(row,k), inv = rotationInverse.get(k,column);
                const double x = rotation.get(k,row), y = rotation.get(k,column);
                if (!java::Double::isFinite(a) || !java::Double::isFinite(inv) ||
                    !java::Double::isFinite(x) || !java::Double::isFinite(y)) return QueryPlacementStatus::Invalid;
                product += a * inv;
                orthogonal += x * y;
            }
            const double expected = row == column ? 1.0 : 0.0;
            if (!java::Double::isFinite(product) || !java::Double::isFinite(orthogonal) ||
                java::Math::abs(product - expected) > 1e-8 ||
                java::Math::abs(orthogonal - expected) > 1e-8) return QueryPlacementStatus::Indeterminate;
        }
    }
    return QueryPlacementStatus::Valid;
}

AffinePlacementStatus SimpleBody::queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const
{
    if (explicitAffinePlacement) {
        forward = affinePlacement.getForward(); inverse = affinePlacement.getInverse();
        return affinePlacement.getStatus();
    }
    const QueryPlacementStatus status = queryPlacementStatus();
    if (status == QueryPlacementStatus::Invalid) return AffinePlacementStatus::Invalid;
    if (status == QueryPlacementStatus::Indeterminate) return AffinePlacementStatus::Indeterminate;
    forward = affinePlacement.getForward(); inverse = affinePlacement.getInverse();
    return affinePlacement.getStatus();
}

Vector3Dd SimpleBody::scaleComponents(const Vector3Dd& value, const Vector3Dd& factors)
{
    return Vector3Dd(
        value.x() * factors.x(),
        value.y() * factors.y(),
        value.z() * factors.z());
}

Vector3Dd SimpleBody::normalizeIfPossible(const Vector3Dd& vector)
{
    if ( vector.length() <= VSDK::EPSILON ) {
        return vector;
    }
    return vector.normalized();
}

/**
A world distance is at least the local one divided by the largest stretch of the
inverse placement. For an arbitrary map that stretch, its spectral norm, is
bounded by the norm of its coefficients as a vector.
@param uniform receives whether the map stretches all the directions equally
@return the factor from a local distance to a bound of the world one
*/
double SimpleBody::distanceScale(const Matrix4x4d& inverse, bool& uniform)
{
    const Vector3Dd x(inverse.get(0, 0), inverse.get(0, 1), inverse.get(0, 2));
    const Vector3Dd y(inverse.get(1, 0), inverse.get(1, 1), inverse.get(1, 2));
    const Vector3Dd z(inverse.get(2, 0), inverse.get(2, 1), inverse.get(2, 2));
    const double squared = x.dotProduct(x);
    const double tolerance = 1e-12 * squared;
    uniform = std::abs(y.dotProduct(y) - squared) <= tolerance && std::abs(z.dotProduct(z) - squared) <= tolerance &&
        std::abs(x.dotProduct(y)) <= tolerance && std::abs(y.dotProduct(z)) <= tolerance &&
        std::abs(z.dotProduct(x)) <= tolerance;
    return 1.0 / java::Math::sqrt(uniform ? squared : squared + y.dotProduct(y) + z.dotProduct(z));
}

SignedDistanceQuality SimpleBody::getSignedDistanceQuality() const
{
    if ( !explicitAffinePlacement && !hasInvertibleScale ) {
        return SignedDistanceQuality::Unsupported;
    }
    const SignedDistanceQuality quality = getLocalSignedDistanceQuality();
    bool uniform = std::abs(scale.x()) == std::abs(scale.y()) && std::abs(scale.y()) == std::abs(scale.z());
    if ( explicitAffinePlacement ) {
        distanceScale(affinePlacement.getInverse(), uniform);
    }
    return quality == SignedDistanceQuality::Exact && !uniform ? SignedDistanceQuality::Bound : quality;
}

double SimpleBody::getSignedDistanceScale() const
{
    if ( explicitAffinePlacement ) {
        bool uniform;
        return distanceScale(affinePlacement.getInverse(), uniform);
    }
    if ( !hasInvertibleScale ) {
        return java::Double::NaN;
    }
    return java::Math::min(std::abs(scale.x()), java::Math::min(std::abs(scale.y()), std::abs(scale.z())));
}

double SimpleBody::signedDistance(const Vector3Dd& point) const
{
    if ( !explicitAffinePlacement && !hasInvertibleScale ) {
        return java::Double::NaN;
    }
    if ( explicitAffinePlacement ) {
        return getSignedDistanceScale() * localSignedDistance(affinePlacement.getInverse().multiply(point));
    }
    const Vector3Dd translated = point.subtract(position);
    if ( hasTranslationOnlyTransform ) {
        return localSignedDistance(translated);
    }
    return getSignedDistanceScale() * localSignedDistance(
        scaleComponents(rotationInverseQuaternion.rotate(translated), inverseScale));
}

bool SimpleBody::isSignedDistanceConvex() const
{
    return (explicitAffinePlacement || hasInvertibleScale) && isLocalSignedDistanceConvex();
}

double SimpleBody::getSignedDistanceSpread() const
{
    return geometry != 0 && denotesPlacedGeometry() ? geometry->getSignedDistanceSpread() : 1;
}

void SimpleBody::prepareSignedDistance(int)
{
    if ( geometry != 0 ) {
        geometry->prepareSignedDistance();
    }
}

SignedDistanceQuality SimpleBody::getLocalSignedDistanceQuality() const
{
    return geometry != 0 && denotesPlacedGeometry() ? geometry->getSignedDistanceQuality() :
        SignedDistanceQuality::Unsupported;
}

double SimpleBody::localSignedDistance(const Vector3Dd& point) const
{
    return geometry != 0 && denotesPlacedGeometry() ? geometry->signedDistance(point) : java::Double::NaN;
}

bool SimpleBody::isLocalSignedDistanceConvex() const
{
    return geometry != 0 && denotesPlacedGeometry() && geometry->isSignedDistanceConvex();
}

double SimpleBody::signedAdvance(const Ray& ray, double t, double length) const
{
    Vector3Dd origin;
    Vector3Dd direction;
    return localizeRay(ray, origin, direction) ?
        localSignedAdvance(Ray::fromAffine(origin, direction), t, length) : java::Double::NaN;
}

double SimpleBody::localSignedAdvance(const Ray& ray, double t, double length) const
{
    return geometry != 0 && denotesPlacedGeometry() ? geometry->signedAdvance(ray, t, length) : java::Double::NaN;
}

bool SimpleBody::boundsAdvance() const
{
    return geometry != 0 && denotesPlacedGeometry() && geometry->getLipschitzField() != nullptr;
}

bool SimpleBody::localizeRay(const Ray& ray, Vector3Dd& outOrigin, Vector3Dd& outDirection) const
{
    if ( explicitAffinePlacement ) {
        outOrigin = affinePlacement.getInverse().multiply(ray.getOrigin());
        outDirection = affinePlacement.getInverse().withoutTranslation().multiply(ray.getDirection());
        return true;
    }
    if ( !hasInvertibleScale ) {
        return false;
    }
    outOrigin = ray.getOrigin().subtract(position);
    outDirection = ray.getDirection();
    if ( !hasTranslationOnlyTransform ) {
        outOrigin = scaleComponents(rotationInverseQuaternion.rotate(outOrigin), inverseScale);
        outDirection = scaleComponents(rotationInverseQuaternion.rotate(outDirection), inverseScale);
    }
    return true;
}
