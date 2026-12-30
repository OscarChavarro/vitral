#ifndef __SIMPLE_BODY__
#define __SIMPLE_BODY__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/environment/scene/SceneSolid.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class Geometry;

#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
class Ray;
class RayHit;
class Image;
class RGBImageUncompressed;
class NormalMap;
class SimpleMaterial;
class Material;
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/scene/AffinePlacement.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryDistanceStatus.h"
class RaySolidClassification;
class GeometryBounds;

/**
The VITRAL scene body: a `SceneSolid` whose placement is edited either as
position, rotation and scale or as an arbitrary affine map, with VITRAL
appearance (material, texture, normal map) and first hit fast paths for
identity and translation-only placements.
*/
class SimpleBody : public SceneSolid {
private:
    AffinePlacement affinePlacement;
    BOOLEAN explicitAffinePlacement;
    Vector3Dd position;
    Vector3Dd scale;
    Matrix4x4d rotation;
    Matrix4x4d rotationInverse;
    Quaterniond rotationQuaternion;
    Quaterniond rotationInverseQuaternion;
    Vector3Dd inverseScale;
    BOOLEAN hasInvertibleScale;
    BOOLEAN hasIdentityRotation;
    BOOLEAN hasUnitScale;
    BOOLEAN hasZeroTranslation;
    BOOLEAN hasTranslationOnlyTransform;
    BOOLEAN hasIdentityTransform;

    /// OWN: material given to `setMaterial`, null when it is of another owner; deleted when replaced or in
    /// the destructor.
    SimpleMaterial* material;
    /// BORROW: material in use, or null: `material`, or the one of the caller of `setMaterialReference`;
    /// never deleted through this pointer.
    SimpleMaterial* materialRef;
    /// OWN: texture given to `setTexture`, null when it is of another owner; deleted when replaced or in
    /// the destructor.
    Image* texture;
    /// BORROW: texture in use, or null: `texture`, or the one of the caller of `setTextureReference`;
    /// never deleted through this pointer.
    Image* textureRef;
    /// OWN: normal map given to `setNormalMap`, null when it is of another owner; deleted when replaced or in
    /// the destructor.
    NormalMap* normalMap;
    /// BORROW: normal map in use, or null: `normalMap`, or the one of the caller of `setNormalMapReference`;
    /// never deleted through this pointer.
    NormalMap* normalMapRef;
    /// OWN: deleted in `SimpleBody::setNormalMap`, `SimpleBody::setNormalMapReference`,
    /// `SimpleBody::~SimpleBody`.
    RGBImageUncompressed* normalMapRgb;


protected:
    /// Only plain SimpleBody instances; subclasses opt in themselves
    virtual BOOLEAN denotesPlacedGeometry() const;
private:
    class QueryPlacementStatus { public: enum Value { Valid, Invalid, Indeterminate }; };
    QueryPlacementStatus::Value queryPlacementStatus() const;
    void updateTransformFlags();
    void updateDecomposedPlacement();
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call; never deleted here.
    BOOLEAN doIntersectionWithAffinePlacement(const Ray& ray, RayHit* hitRef,
        RayQueryWorkspace* workspaceRef) const;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    void doExtraInformationWithAffinePlacement(const Ray& ray, double t, RayHit* hitRef) const;
    static BOOLEAN isIdentityRotation(const Matrix4x4d& matrix);
    static Vector3Dd scaleComponents(const Vector3Dd& value, const Vector3Dd& factors);
    static Vector3Dd normalizeIfPossible(const Vector3Dd& vector);
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call; never deleted here.
    BOOLEAN doIntersectionWithTranslationOnly(const Ray& inOutRay, RayHit* outHitRef, int requiredDetailMask,
        RayQueryWorkspace* workspaceRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    BOOLEAN doIntersectionWithTranslationOnlySphereFastPath(const Ray& inOutRay, RayHit* outHitRef) const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    virtual BOOLEAN supportsDecomposedPlacement() const { return !explicitAffinePlacement; }
    SimpleBody();
    virtual ~SimpleBody();

    virtual Matrix4x4d getRotation() const;
    virtual void setRotation(const Matrix4x4d& rotation);
    virtual Matrix4x4d getRotationInverse() const;
    virtual void setRotationInverse(const Matrix4x4d& rotationInverse);

    /// BORROW (return): attribute `materialRef`; never deleted by the caller.
    virtual SimpleMaterial* getMaterial() const;
    /// BORROW (return): attribute `materialRef`; never deleted by the caller.
    virtual Material* getSurfaceMaterial() const;

    /**
    The appearances of the surfaces of this body, numbered from 0: the
    material index of its hits (`RayHit::getMaterialIndex`) is one of these
    numbers. A plain body has one; a body made of parts, its own (0) and
    those of its parts.
    */
    virtual int getNumberOfAppearances() const;
    virtual SurfaceAppearance getAppearance(int index) const;

    /**
    Sets the material, taking its ownership (it is deleted with this body or
    when replaced).
    @param m new material, or null
    */
    /// OWN: `m`: ownership passes to this body; deleted when replaced or in the destructor.
    void setMaterial(SimpleMaterial* m);

    /**
    Sets a material shared with other owners: this body does not delete it. If
    it is the material that this body already owns, the body keeps its ownership.
    @param mRef shared material, or null
    */
    /// BORROW: `mRef`: material of another owner; must outlive this body or be replaced before;
    /// never deleted here.
    void setMaterialReference(SimpleMaterial* mRef);

    /// BORROW (return): attribute `textureRef`; never deleted by the caller.
    Image* getTexture() const;
    /**
    Sets the texture, taking its ownership (it is deleted with this body or
    when replaced).
    @param in new texture, or null
    */
    /// OWN: `in`: ownership passes to this body; deleted when replaced or in the destructor.
    void setTexture(Image* in);
    /**
    Sets a texture shared with other owners, such as a scene resource
    (`SimpleScene::addImage`): this body does not delete it. If it is the
    texture that this body already owns, the body keeps its ownership.
    @param inRef shared texture, or null
    */
    /// BORROW: `inRef`: image of another owner, as `SimpleScene::addImage`; must outlive this body;
    /// never deleted here.
    void setTextureReference(Image* inRef);

    /// BORROW (return): attribute `normalMapRef`; never deleted by the caller.
    NormalMap* getNormalMap() const;
    /// BORROW (return): attribute `normalMapRgb`; never deleted by the caller.
    RGBImageUncompressed* getNormalMapRgb() const;
    /**
    Sets the normal map, taking its ownership.
    @param in new normal map, or null
    */
    /// OWN: `in`: ownership passes to this body; deleted when replaced or in the destructor.
    void setNormalMap(NormalMap* in);
    /**
    Sets a normal map shared with other owners, such as a scene resource
    (`SimpleScene::addNormalMap`): this body does not delete it. The body
    keeps its own RGB encoding of the map. If it is the normal map that this
    body already owns, the body keeps its ownership.
    @param inRef shared normal map, or null
    */
    /// BORROW: `inRef`: normal map of another owner, as `SimpleScene::addNormalMap`; must outlive
    /// this body; never deleted here.
    void setNormalMapReference(NormalMap* inRef);

    virtual Vector3Dd getPosition() const;
    virtual void setPosition(const Vector3Dd& p);

    virtual Vector3Dd getScale() const;
    virtual Matrix4x4d getTransformationMatrix() const;
    virtual Matrix4x4d getAffinePlacement() const;
    virtual AffinePlacementStatus::Value setAffinePlacement(const Matrix4x4d& forward, const Matrix4x4d& inverse);
    // Reset to identity and re-enable decomposed editing.
    virtual void resetAffinePlacement();
    virtual AffinePlacementStatus::Value queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const;
    virtual void setScale(const Vector3Dd& s);
    /**
    @return an object space normal in world space (by the inverse transpose
    of the placement), normalized when it is not null
    */
    Vector3Dd transformNormalToWorld(const Vector3Dd& normal) const;

    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inRay) const;
    /**
    Whether the first-hit query of this body, without surface detail, is the
    one of a sphere in world coordinates.
    @param centerAndRadiusRef receives the four values when it is
    */
    /// BORROW: `centerAndRadiusRef`: valid during the call; never deleted here.
    BOOLEAN queryTranslatedSphere(double* centerAndRadiusRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef,
        RayQueryWorkspace* workspaceRef) const;
    int computeQuantitativeInvisibility(const Vector3Dd& origin, const Vector3Dd& p) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const;
};

#endif
