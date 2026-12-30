#ifndef __SIMPLE_BODY__
#define __SIMPLE_BODY__

#include "vsdk/toolkit/environment/scene/SceneSolid.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class Geometry;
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
    bool explicitAffinePlacement;
    Vector3Dd position;
    Vector3Dd scale;
    Matrix4x4d rotation;
    Matrix4x4d rotationInverse;
    Quaterniond rotationQuaternion;
    Quaterniond rotationInverseQuaternion;
    Vector3Dd inverseScale;
    bool hasInvertibleScale;
    bool hasIdentityRotation;
    bool hasUnitScale;
    bool hasZeroTranslation;
    bool hasTranslationOnlyTransform;
    bool hasIdentityTransform;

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
    bool denotesPlacedGeometry() const override;
private:
    enum class QueryPlacementStatus { Valid, Invalid, Indeterminate };
    QueryPlacementStatus queryPlacementStatus() const;
    void updateTransformFlags();
    static double distanceScale(const Matrix4x4d& inverse, bool& uniform);
    void updateDecomposedPlacement();
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call; never deleted here.
    bool doIntersectionWithAffinePlacement(const Ray& ray, RayHit* hitRef,
        RayQueryWorkspace* workspaceRef) const;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    void doExtraInformationWithAffinePlacement(const Ray& ray, double t, RayHit* hitRef,
        bool ofSignedDistance = false) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    void fillSurfaceInformation(RayHit* outDataRef, bool ofSignedDistance) const;
    static bool isIdentityRotation(const Matrix4x4d& matrix);
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call; never deleted here.
    bool doIntersectionWithTranslationOnly(const Ray& inOutRay, RayHit* outHitRef, int requiredDetailMask,
        RayQueryWorkspace* workspaceRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    bool doIntersectionWithTranslationOnlySphereFastPath(const Ray& inOutRay, RayHit* outHitRef) const;
    static Vector3Dd scaleComponents(const Vector3Dd& value, const Vector3Dd& factors);
    static Vector3Dd normalizeIfPossible(const Vector3Dd& vector);

public:
    virtual bool supportsDecomposedPlacement() const { return !explicitAffinePlacement; }
    SimpleBody();
    virtual ~SimpleBody();

    virtual Matrix4x4d getRotation() const;
    virtual void setRotation(const Matrix4x4d& rotation);
    virtual Matrix4x4d getRotationInverse() const;
    virtual void setRotationInverse(const Matrix4x4d& rotationInverse);

    /// BORROW (return): attribute `materialRef`; never deleted by the caller.
    virtual SimpleMaterial* getMaterial() const;
    /// BORROW (return): attribute `materialRef`; never deleted by the caller.
    Material* getSurfaceMaterial() const override;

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
    Matrix4x4d getAffinePlacement() const override;
    AffinePlacementStatus setAffinePlacement(const Matrix4x4d& forward, const Matrix4x4d& inverse) override;
    // Reset to identity and re-enable decomposed editing.
    void resetAffinePlacement() override;
    AffinePlacementStatus queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const override;
    virtual void setScale(const Vector3Dd& s);

    /**
    Java-only helper (kept from the previous Java port, used by the hidden
    surface renderer): object-space normal to unit world-space normal.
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
    bool queryTranslatedSphere(double* centerAndRadiusRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    bool doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef) const override;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call; never deleted here.
    bool doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef,
        RayQueryWorkspace* workspaceRef) const override;
    /**
    The distance of the geometry times the smallest scale of the placement,
    which is exact when the placement scales all the directions equally and a
    bound of the distance otherwise.
    */
    SignedDistanceQuality getSignedDistanceQuality() const override;
    double signedDistance(const Vector3Dd& point) const override;
    /**
    @return the factor from the distances in the coordinates of the geometry to
    bounds of those of the world; NaN without a placement that can be inverted
    */
    double getSignedDistanceScale() const;
    /** An affine placement keeps the convexity of a function */
    bool isSignedDistanceConvex() const override;
    /** No scale changes the relative error of a distance */
    double getSignedDistanceSpread() const override;

    /**
    `Geometry::prepareSignedDistance` for the geometry of this body.
    @param csgRegionLevels levels of the grid that a constructive solid builds
    to simplify its distance by regions (see `CsgRegionGrid`), or 0 without it
    */
    virtual void prepareSignedDistance(int csgRegionLevels);

    /** `Geometry::signedAdvance` with a ray of the world, whose t is the same in local coordinates */
    double signedAdvance(const Ray& ray, double t, double length) const override;
    /** @return true if `signedAdvance` knows more than the distance: with a field, or in a constructive solid */
    virtual bool boundsAdvance() const;

    /**
    The ray in the coordinates of the geometry. Its direction is not
    normalized, so each parameter t is the same point in both rays.
    @return false if the placement has no inverse
    */
    bool localizeRay(const Ray& ray, Vector3Dd& outOrigin, Vector3Dd& outDirection) const;

protected:
    /** The signed distance in the coordinates of this body, before its placement: that of its geometry */
    virtual SignedDistanceQuality getLocalSignedDistanceQuality() const;
    virtual double localSignedDistance(const Vector3Dd& point) const;
    virtual bool isLocalSignedDistanceConvex() const;
    virtual double localSignedAdvance(const Ray& ray, double t, double length) const;

public:
    int computeQuantitativeInvisibility(const Vector3Dd& origin, const Vector3Dd& p) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const override;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    void doSignedDistanceInformation(const Ray& ray, double t, RayHit* outDataRef) const override;
};

#endif
