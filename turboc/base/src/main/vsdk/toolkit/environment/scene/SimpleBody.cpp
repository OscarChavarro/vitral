#include <float.h>
#include <math.h>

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
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
#include "vsdk/toolkit/environment/scene/AffineToleranceMap.h"
#include "vsdk/toolkit/common/numerics/FloatingInterval.h"
#include "vsdk/toolkit/environment/scene/AffinePlacement.h"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistance.h"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBounds.h"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistance.h"
#include "vsdk/toolkit/environment/scene/InstanceRayCrossingBuffer.h"
SimpleBody::SimpleBody()
    : SceneSolid(), affinePlacement(), explicitAffinePlacement(FALSE), position(0, 0, 0), scale(1, 1, 1), rotation(), rotationInverse(),
      rotationQuaternion(rotation.exportToQuaternion()), rotationInverseQuaternion(rotationInverse.exportToQuaternion()),
      inverseScale(1, 1, 1), hasInvertibleScale(TRUE),
      hasIdentityRotation(TRUE), hasUnitScale(TRUE), hasZeroTranslation(TRUE),
      hasTranslationOnlyTransform(TRUE), hasIdentityTransform(TRUE),
      material(0), ownsMaterial(TRUE), texture(0), ownsTexture(TRUE), normalMap(0), ownsNormalMap(TRUE), normalMapRgb(0)
{
}

SimpleBody::~SimpleBody()
{
    delete normalMapRgb;
    if ( material != 0 ) {
        if ( ownsMaterial ) {
            delete material;
        }
        material = 0;
    }
    if ( texture != 0 && ownsTexture ) {
        delete texture;
    }
    texture = 0;
    if ( normalMap != 0 && ownsNormalMap ) {
        delete normalMap;
    }
    normalMap = 0;
}

BOOLEAN SimpleBody::denotesPlacedGeometry() const { return getClass()==&SimpleBody::CLASS; }

BOOLEAN SimpleBody::isIdentityRotation(const Matrix4x4d& matrix)
{
    return
        Cpp98Support::abs(matrix.get(0, 0) - 1.0) <= VSDK::EPSILON &&
        Cpp98Support::abs(matrix.get(0, 1)) <= VSDK::EPSILON &&
        Cpp98Support::abs(matrix.get(0, 2)) <= VSDK::EPSILON &&
        Cpp98Support::abs(matrix.get(1, 0)) <= VSDK::EPSILON &&
        Cpp98Support::abs(matrix.get(1, 1) - 1.0) <= VSDK::EPSILON &&
        Cpp98Support::abs(matrix.get(1, 2)) <= VSDK::EPSILON &&
        Cpp98Support::abs(matrix.get(2, 0)) <= VSDK::EPSILON &&
        Cpp98Support::abs(matrix.get(2, 1)) <= VSDK::EPSILON &&
        Cpp98Support::abs(matrix.get(2, 2) - 1.0) <= VSDK::EPSILON;
}

void SimpleBody::updateTransformFlags()
{
    hasIdentityRotation = isIdentityRotation(rotation);
    hasUnitScale =
        Cpp98Support::abs(scale.x() - 1.0) <= VSDK::EPSILON &&
        Cpp98Support::abs(scale.y() - 1.0) <= VSDK::EPSILON &&
        Cpp98Support::abs(scale.z() - 1.0) <= VSDK::EPSILON;
    hasZeroTranslation =
        Cpp98Support::abs(position.x()) <= VSDK::EPSILON &&
        Cpp98Support::abs(position.y()) <= VSDK::EPSILON &&
        Cpp98Support::abs(position.z()) <= VSDK::EPSILON;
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
    if (explicitAffinePlacement) throw IllegalStateException("Rotation is not defined for an arbitrary affine placement");
    return rotation;
}
void SimpleBody::setRotation(const Matrix4x4d& r)
{
    if (explicitAffinePlacement) throw IllegalStateException("Cannot decompose an arbitrary affine placement");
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
    if (explicitAffinePlacement) throw IllegalStateException("Rotation is not defined for an arbitrary affine placement");
    return rotationInverse;
}
void SimpleBody::setRotationInverse(const Matrix4x4d& ri)
{
    if (explicitAffinePlacement) throw IllegalStateException("Cannot decompose an arbitrary affine placement");
    Matrix4x4d sanitized = ri.withoutTranslation();
    rotationInverseQuaternion = sanitized.exportToQuaternion().normalized();
    rotationInverse = sanitized;
    rotationQuaternion = rotationInverseQuaternion.conjugated();
    rotation = Matrix4x4d().importFromQuaternion(rotationQuaternion);
    updateTransformFlags();
    updateDecomposedPlacement();
    markModified();
}

SimpleMaterial* SimpleBody::getMaterial() const { return material; }
void SimpleBody::setMaterial(SimpleMaterial* m)
{
    if ( material != m && material != 0 && ownsMaterial ) {
        delete material;
    }
    material = m;
    ownsMaterial = TRUE;
    markModified();
}

void SimpleBody::setMaterialReference(SimpleMaterial* m)
{
    if ( material != m && material != 0 && ownsMaterial ) {
        delete material;
    }
    material = m;
    ownsMaterial = FALSE;
    markModified();
}
Image* SimpleBody::getTexture() const { return texture; }
void SimpleBody::setTexture(Image* in)
{
    if ( texture != in && texture != 0 && ownsTexture ) {
        delete texture;
    }
    texture = in;
    ownsTexture = TRUE;
    markModified();
}
void SimpleBody::setTextureReference(Image* in)
{
    if ( texture != in && texture != 0 && ownsTexture ) {
        delete texture;
    }
    texture = in;
    ownsTexture = FALSE;
    markModified();
}
NormalMap* SimpleBody::getNormalMap() const { return normalMap; }
RGBImageUncompressed* SimpleBody::getNormalMapRgb() const { return normalMapRgb; }

void SimpleBody::setNormalMap(NormalMap* in)
{
    if ( normalMap != in && normalMap != 0 && ownsNormalMap ) {
        delete normalMap;
    }
    normalMap = in;
    ownsNormalMap = TRUE;
    delete normalMapRgb;
    normalMapRgb = in ? new NormalMapTexture(*in) : 0;
    markModified();
}
void SimpleBody::setNormalMapReference(NormalMap* in)
{
    if ( normalMap != in && normalMap != 0 && ownsNormalMap ) {
        delete normalMap;
    }
    normalMap = in;
    ownsNormalMap = FALSE;
    delete normalMapRgb;
    normalMapRgb = in ? new NormalMapTexture(*in) : 0;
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
            throw IllegalStateException("Invalid affine translation");
        affinePlacement = candidate;
        markModified();
        return;
    }
    position = p; updateTransformFlags(); updateDecomposedPlacement(); markModified();
}
Vector3Dd SimpleBody::getScale() const {
    if (explicitAffinePlacement) throw IllegalStateException("Scale is not defined for an arbitrary affine placement");
    return scale;
}
Matrix4x4d SimpleBody::getTransformationMatrix() const { return affinePlacement.getForward(); }
Matrix4x4d SimpleBody::getAffinePlacement() const { return affinePlacement.getForward(); }
AffinePlacementStatus::Value SimpleBody::setAffinePlacement(const Matrix4x4d& forward, const Matrix4x4d& inverse)
{
    AffinePlacement candidate;
    const AffinePlacementStatus::Value status = candidate.assign(forward,inverse);
    if (status != AffinePlacementStatus::Valid) return status;
    affinePlacement = candidate;
    explicitAffinePlacement = TRUE;
    markModified();
    return status;
}

void SimpleBody::resetAffinePlacement()
{
    explicitAffinePlacement = FALSE;
    position = Vector3Dd(); scale = Vector3Dd(1,1,1); inverseScale = Vector3Dd(1,1,1);
    rotation = Matrix4x4d::identityMatrix(); rotationInverse = rotation;
    rotationQuaternion = rotation.exportToQuaternion(); rotationInverseQuaternion = rotationQuaternion;
    hasInvertibleScale = TRUE;
    updateTransformFlags(); updateDecomposedPlacement(); markModified();
}

void SimpleBody::setScale(const Vector3Dd& s)
{
    if (explicitAffinePlacement) throw IllegalStateException("Cannot decompose an arbitrary affine placement");
    scale = s;
    hasInvertibleScale =
        Cpp98Support::abs(scale.x()) > VSDK::EPSILON &&
        Cpp98Support::abs(scale.y()) > VSDK::EPSILON &&
        Cpp98Support::abs(scale.z()) > VSDK::EPSILON;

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
        const Matrix4x4d& inverse = affinePlacement.getInverse();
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

BOOLEAN SimpleBody::queryTranslatedSphere(double* centerAndRadius) const
{
    // A subclass may answer the ray queries in another way
    if ( getClass() != &SimpleBody::CLASS || geometry == 0 || explicitAffinePlacement || !hasInvertibleScale ||
         !hasTranslationOnlyTransform || !hasSphereGeometry() ) {
        return FALSE;
    }
    centerAndRadius[0] = position.x();
    centerAndRadius[1] = position.y();
    centerAndRadius[2] = position.z();
    centerAndRadius[3] = ((const Sphere*)(geometry))->getRadius();
    return TRUE;
}

BOOLEAN SimpleBody::doIntersectionWithTranslationOnlySphereFastPath(const Ray& inOutRay, RayHit* outHit) const
{
    const Sphere* sphere = ((const Sphere*)(geometry));
    double t, farT;
    if (Sphere::intersectionRoots(inOutRay.getOrigin().subtract(position),
            inOutRay.getDirection(), sphere->getRadius(),
            RayCrossingQuery(0, Double::POSITIVE_INFINITY), t, farT) == 0) {
        return FALSE;
    }

    if ( outHit != 0 ) {
        if ( outHit->shouldStoreRay() ) {
            outHit->setRay(inOutRay.withT(t));
        }
        else {
            outHit->setHitDistance(t);
        }
    }
    return TRUE;
}

BOOLEAN SimpleBody::doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHit) const
{
    return doIntersectionFirstHit(inOutRay, outHit, (RayQueryWorkspace*)NULL);
}

BOOLEAN SimpleBody::doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHit,
    RayQueryWorkspace* workspace) const
{
    if ( geometry == 0 || (!explicitAffinePlacement && !hasInvertibleScale) ) {
        return FALSE;
    }
    if (explicitAffinePlacement) return doIntersectionWithAffinePlacement(inOutRay, outHit, workspace);

    const int requestedDetailMask = outHit != 0 ? outHit->getRequiredDetailMask() : RayHit::DETAIL_NONE;

    if ( hasTranslationOnlyTransform && requestedDetailMask == RayHit::DETAIL_NONE && hasSphereGeometry() ) {
        return doIntersectionWithTranslationOnlySphereFastPath(inOutRay, outHit);
    }

    if ( hasIdentityTransform ) {
        if ( !SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), inOutRay, outHit, workspace) ) {
            return FALSE;
        }
        if ( requestedDetailMask != RayHit::DETAIL_NONE ) {
            outHit->setObjectPoint(outHit->getPoint());
            outHit->setMaterialIndex(0);
        }
        return TRUE;
    }

    if ( hasTranslationOnlyTransform ) {
        return doIntersectionWithTranslationOnly(inOutRay, outHit, requestedDetailMask, workspace);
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
        return FALSE;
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
    const BOOLEAN requestedStoreRay = outHit != 0 ? outHit->shouldStoreRay() : FALSE;

    if ( outHit != 0 ) {
        outHit->setStoreRay(FALSE);
        outHit->resetForDistanceOnly();
        if ( !SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, outHit, workspace) ) {
            outHit->setStoreRay(requestedStoreRay);
            outHit->setRequiredDetailMask(requestedDetailMask);
            return FALSE;
        }
    }
    else {
        RayHit localHitStorage;
        localHitStorage.setStoreRay(FALSE);
        localHitStorage.resetForDistanceOnly();
        if ( !SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, &localHitStorage, workspace) ) {
            return FALSE;
        }
    }

    if ( outHit != 0 ) {
        double localHitT;
        if ( outHit->getRay() != 0 ) {
            localHitT = outHit->getRay()->getT();
        }
        else if ( outHit->hasHitDistance() ) {
            localHitT = outHit->getHitDistance();
        }
        else {
            return FALSE;
        }

        double worldT = localHitT / localDirectionLength;

        outHit->setStoreRay(requestedStoreRay);
        outHit->setRequiredDetailMask(requestedDetailMask);
        if ( requestedStoreRay || requestedDetailMask != RayHit::DETAIL_NONE ) {
            Ray worldRay = inOutRay.withT(worldT);
            outHit->setRay(worldRay);
            if ( requestedDetailMask != RayHit::DETAIL_NONE ) {
                doExtraInformation(worldRay, worldT, outHit);
            }
        }
        else {
            outHit->setHitDistance(worldT);
        }
    }
    return TRUE;
}

BOOLEAN SimpleBody::doIntersectionWithAffinePlacement(const Ray& ray, RayHit* outHit,
    RayQueryWorkspace* workspace) const
{
    const Matrix4x4d& inverse = affinePlacement.getInverse();
    const Vector3Dd origin = inverse.multiply(ray.getOrigin());
    const Vector3Dd direction = inverse.withoutTranslation().multiply(ray.getDirection());
    const double length = direction.length();
    if (!Double::isFinite(length) || length <= VSDK::EPSILON) return FALSE;
    double localT = ray.getT();
    if (localT >= DBL_MAX / length) localT = DBL_MAX; else localT *= length;
    const Ray localRay(origin, direction, localT);
    RayHit localHit(RayHit::DETAIL_NONE, FALSE);
    if (!SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, &localHit, workspace)) return FALSE;
    const double distance = localHit.getRay() ? localHit.getRay()->getT() : localHit.getHitDistance();
    if (!localHit.getRay() && !localHit.hasHitDistance()) return FALSE;
    const double worldT = distance / length;
    if (!Double::isFinite(worldT)) return FALSE;
    if (outHit) {
        outHit->setMeshIndex(localHit.getMeshIndex());
        outHit->setTriangleIndex(localHit.getTriangleIndex());
        if (outHit->shouldStoreRay() || outHit->needsAnySurfaceData()) {
            const Ray worldRay = ray.withT(worldT);
            outHit->setRay(worldRay);
            if (outHit->needsAnySurfaceData()) doExtraInformationWithAffinePlacement(worldRay, worldT, outHit);
        } else outHit->setHitDistance(worldT);
    }
    return TRUE;
}

void SimpleBody::doExtraInformationWithAffinePlacement(const Ray& ray, double t, RayHit* hit) const
{
    const Matrix4x4d& forward = affinePlacement.getForward();
    const Matrix4x4d& inverse = affinePlacement.getInverse();
    const Vector3Dd origin = inverse.multiply(ray.getOrigin());
    const Vector3Dd rawDirection = inverse.withoutTranslation().multiply(ray.getDirection());
    const double length = rawDirection.length();
    if (!Double::isFinite(length) || length <= VSDK::EPSILON) return;
    const Ray localRay(origin, rawDirection, t*length);
    geometry->doExtraInformation(localRay, t*length, hit);
    if (hit->needsPoint()) {
        hit->setObjectPoint(hit->getPoint());
        hit->setPoint(forward.multiply(hit->getPoint()));
    }
    if (hit->needsNormal()) {
        const Vector3Dd n = hit->getNormal();
        hit->setNormal(Vector3Dd(
            inverse.get(0,0)*n.x()+inverse.get(1,0)*n.y()+inverse.get(2,0)*n.z(),
            inverse.get(0,1)*n.x()+inverse.get(1,1)*n.y()+inverse.get(2,1)*n.z(),
            inverse.get(0,2)*n.x()+inverse.get(1,2)*n.y()+inverse.get(2,2)*n.z()).normalized());
    }
    if (hit->needsTangent()) hit->setTangent(forward.withoutTranslation().multiply(hit->getTangent()).normalized());
    hit->setMaterialIndex(0);
    hit->setRay(ray.withT(t));
}

BOOLEAN SimpleBody::doIntersectionWithTranslationOnly(
    const Ray& inOutRay,
    RayHit* outHit,
    int requiredDetailMask,
    RayQueryWorkspace* workspace) const
{
    Ray localRay = inOutRay.withOrigin(inOutRay.getOrigin().subtract(position));

    RayHit localHitStorage;
    RayHit* hit = outHit != 0 ? outHit : &localHitStorage;

    if ( requiredDetailMask == RayHit::DETAIL_NONE ) {
        hit->resetForDistanceOnly();
    }
    else {
        hit->reset(requiredDetailMask);
    }

    if ( !SurfaceRayIntersection::doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, hit, workspace) ) {
        return FALSE;
    }

    double localHitT;
    if ( hit->getRay() != 0 ) {
        localHitT = hit->getRay()->getT();
    }
    else if ( hit->hasHitDistance() ) {
        localHitT = hit->getHitDistance();
    }
    else {
        return FALSE;
    }

    if ( outHit != 0 ) {
        if ( outHit->shouldStoreRay() || outHit->needsAnySurfaceData() ) {
            outHit->setRay(inOutRay.withT(localHitT));
        }
        else {
            outHit->setHitDistance(localHitT);
        }
        if ( outHit->needsPoint() ) {
            outHit->setObjectPoint(hit->getPoint());
            outHit->setPoint(hit->getPoint().add(position));
        }
        if ( outHit->needsNormal() ) {
            outHit->setNormal(hit->getNormal());
        }
        if ( outHit->needsTextureCoordinates() ) {
            outHit->setU(hit->getU());
            outHit->setV(hit->getV());
        }
        if ( outHit->needsTangent() ) {
            outHit->setTangent(hit->getTangent());
        }
        outHit->setMaterialIndex(0);
    }

    return TRUE;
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

void SimpleBody::doExtraInformation(const Ray&, double, RayHit* outData) const
{
    if ( outData == 0 || geometry == 0 || (!explicitAffinePlacement && !hasInvertibleScale) ) return;
    if (explicitAffinePlacement) {
        if (outData->getRay()) doExtraInformationWithAffinePlacement(*outData->getRay(), outData->getRay()->getT(), outData);
        return;
    }

    const Ray* worldRayPtr = outData->getRay();
    if ( worldRayPtr == 0 ) {
        outData->setMaterialIndex(0);
        return;
    }

    const Ray worldRay = *worldRayPtr;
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
        outData->setMaterialIndex(0);
        return;
    }
    localDirection = localDirection.multiply(1.0 / localDirLength);
    double localT = worldT * localDirLength;
    Ray localRay(localOrigin, localDirection, localT);

    geometry->doExtraInformation(localRay, localT, outData);

    if ( outData->needsPoint() ) {
        outData->setObjectPoint(outData->getPoint());
        Vector3Dd worldPoint = rotation.multiply(Vector3Dd(
            outData->getPoint().x() * scale.x(),
            outData->getPoint().y() * scale.y(),
            outData->getPoint().z() * scale.z())).add(position);
        outData->setPoint(worldPoint);
    }

    if ( outData->needsNormal() ) {
        Vector3Dd worldNormal = rotation.multiply(Vector3Dd(
            outData->getNormal().x() * inverseScale.x(),
            outData->getNormal().y() * inverseScale.y(),
            outData->getNormal().z() * inverseScale.z())).normalized();
        outData->setNormal(worldNormal);
    }

    if ( outData->needsTangent() ) {
        Vector3Dd worldTangent = rotation.multiply(Vector3Dd(
            outData->getTangent().x() * scale.x(),
            outData->getTangent().y() * scale.y(),
            outData->getTangent().z() * scale.z())).normalized();
        outData->setTangent(worldTangent);
    }

    outData->setMaterialIndex(0);
    outData->setRay(worldRay.withT(worldT));
}

const Class SimpleBody::CLASS = { "SimpleBody", &SceneSolid::CLASS };

const Class *
SimpleBody::getClass() const
{
    return &CLASS;
}
Material* SimpleBody::getSurfaceMaterial() const { return material; }

int SimpleBody::getNumberOfAppearances() const { return 1; }

SurfaceAppearance SimpleBody::getAppearance(int) const { return SurfaceAppearance(material, texture, normalMap); }


SimpleBody::QueryPlacementStatus::Value SimpleBody::queryPlacementStatus() const
{
    if (!Double::isFinite(position.x()) || !Double::isFinite(position.y()) ||
        !Double::isFinite(position.z()) || !Double::isFinite(scale.x()) ||
        !Double::isFinite(scale.y()) || !Double::isFinite(scale.z()) ||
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
                if (!Double::isFinite(a) || !Double::isFinite(inv) ||
                    !Double::isFinite(x) || !Double::isFinite(y)) return QueryPlacementStatus::Invalid;
                product += a * inv;
                orthogonal += x * y;
            }
            const double expected = row == column ? 1.0 : 0.0;
            if (!Double::isFinite(product) || !Double::isFinite(orthogonal) ||
                Math::abs(product - expected) > 1e-8 ||
                Math::abs(orthogonal - expected) > 1e-8) return QueryPlacementStatus::Indeterminate;
        }
    }
    return QueryPlacementStatus::Valid;
}

AffinePlacementStatus::Value SimpleBody::queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const
{
    if (explicitAffinePlacement) {
        forward = affinePlacement.getForward(); inverse = affinePlacement.getInverse();
        return affinePlacement.getStatus();
    }
    const QueryPlacementStatus::Value status = queryPlacementStatus();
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
