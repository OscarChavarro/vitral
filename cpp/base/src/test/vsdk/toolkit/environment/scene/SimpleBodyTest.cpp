#include <memory>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

/*
Placement and first hit of the bodies of a scene. The expected hits come from
applying the placement to the sphere or box by hand, and the same placement
given as position, rotation and scale or as an affine map must give the same.
C++ port of Java's `SimpleBodyTest`.
*/
namespace {

const double TOLERANCE = 1e-9;

Ray down()
{
    return Ray(Vector3Dd(0.5, 0, 10), Vector3Dd(0, 0, -1));
}

void placeSphere(SimpleBody& body)
{
    body.setGeometry(new Sphere(1));
}

/** x' = x + amount*y */
Matrix4x4d shearedBy(double amount)
{
    return Matrix4x4d::identityMatrix().withVal(0, 1, amount);
}

void expectVector(const Vector3Dd& expected, const Vector3Dd& actual)
{
    EXPECT_LT(actual.subtract(expected).length(), TOLERANCE)
        << actual.x() << " " << actual.y() << " " << actual.z() << ", expected " << expected.x() << " " << expected.y() << " " << expected.z();
}

struct NamedBody {
    std::string name;
    std::unique_ptr<SimpleBody> body;

    explicit NamedBody(const char* inName) : name(inName), body(new SimpleBody())
    {
        placeSphere(*body);
    }
};

/** Placements of the unit sphere, one for each path of the first hit. */
std::vector<NamedBody> placements()
{
    std::vector<NamedBody> bodies;
    bodies.emplace_back("identity");
    bodies.emplace_back("translation");
    bodies.back().body->setPosition(Vector3Dd(0.25, 0, 1));
    bodies.emplace_back("scale");
    bodies.back().body->setScale(Vector3Dd(2, 1, 3));
    bodies.emplace_back("scale, rotation and translation");
    bodies.back().body->setScale(Vector3Dd(3, 2, 1));
    bodies.back().body->setRotation(
        Matrix4x4d().axisRotation(java::Math::PI / 2, 0, 1, 0));
    bodies.back().body->setPosition(Vector3Dd(0.25, 0, 1));
    bodies.emplace_back("shear");
    bodies.back().body->setAffinePlacement(shearedBy(0.5), shearedBy(-0.5));
    return bodies;
}

}

TEST(SimpleBodyTest, given_everyKindOfPlacement_when_intersected_then_thePointIsOnThePlacedSurface)
{
    // 1. Arrange
    const Ray ray = down();
    for ( NamedBody& entry : placements() ) {
        SCOPED_TRACE(entry.name);
        SimpleBody& body = *entry.body;
        RayHit hit(RayHit::DETAIL_ALL);

        // Action
        bool found = body.doIntersectionFirstHit(ray, &hit);

        // Assert
        ASSERT_TRUE(found);
        expectVector(ray.getOrigin().add(
            ray.getDirection().multiply(hit.getRay()->getT())), hit.getPoint());
        Vector3Dd local = body.getTransformationMatrix().inverse().multiply(hit.getPoint());
        EXPECT_NEAR(1, local.length(), TOLERANCE);
        // The nearest of the two points, with the normal outwards
        EXPECT_GT(hit.getPoint().z(), body.getPosition().z());
        expectVector(body.transformNormalToWorld(local), hit.getNormal());
        EXPECT_NEAR(1, hit.getNormal().length(), TOLERANCE);
        EXPECT_LT(hit.getNormal().dotProduct(ray.getDirection()), 0);
        // C++ note: `transformPointToWorld` exists only in Java
        expectVector(hit.getPoint(), body.getTransformationMatrix().multiply(local));
    }
}

TEST(SimpleBodyTest, given_everyKindOfPlacement_when_onlyTheDistanceIsAsked_then_isTheSameAsWithDetails)
{
    // 1. Arrange
    for ( NamedBody& entry : placements() ) {
        SCOPED_TRACE(entry.name);
        SimpleBody& body = *entry.body;
        RayHit detailed(RayHit::DETAIL_ALL);
        RayHit withRay(RayHit::DETAIL_NONE, true);
        RayHit distanceOnly(RayHit::DETAIL_NONE, false);

        // Action
        body.doIntersectionFirstHit(down(), &detailed);
        bool foundWithRay = body.doIntersectionFirstHit(down(), &withRay);
        bool foundDistance = body.doIntersectionFirstHit(down(), &distanceOnly);
        bool foundWithoutHit = body.doIntersectionFirstHit(down(), nullptr);
        std::unique_ptr<Ray> ray(body.doIntersectionFirstHit(down()));

        // Assert
        ASSERT_TRUE(foundWithRay && foundDistance && foundWithoutHit);
        ASSERT_NE(nullptr, ray);
        double t = detailed.getRay()->getT();
        EXPECT_NEAR(t, withRay.getRay()->getT(), TOLERANCE);
        EXPECT_EQ(nullptr, distanceOnly.getRay());
        EXPECT_NEAR(t, distanceOnly.getHitDistance(), TOLERANCE);
        EXPECT_NEAR(t, ray->getT(), TOLERANCE);
    }
}

TEST(SimpleBodyTest, given_aRayThatMisses_when_intersected_then_thereIsNoHitAndTheRequestIsKept)
{
    // 1. Arrange
    const Ray away(Vector3Dd(50, 0, 10), Vector3Dd(0, 0, -1));
    for ( NamedBody& entry : placements() ) {
        SCOPED_TRACE(entry.name);
        SimpleBody& body = *entry.body;
        RayHit hit(RayHit::DETAIL_NORMAL);
        RayHit distanceHit(RayHit::DETAIL_NONE, false);

        // Action
        bool found = body.doIntersectionFirstHit(away, &hit);
        bool foundWithoutHit = body.doIntersectionFirstHit(away, nullptr);
        bool foundDistance = body.doIntersectionFirstHit(away, &distanceHit);
        std::unique_ptr<Ray> ray(body.doIntersectionFirstHit(away));

        // Assert
        EXPECT_FALSE(found || foundWithoutHit || foundDistance);
        EXPECT_EQ(nullptr, ray);
        EXPECT_EQ((int)RayHit::DETAIL_NORMAL, hit.getRequiredDetailMask());
        EXPECT_TRUE(hit.shouldStoreRay());
    }
}

TEST(SimpleBodyTest, given_aBodyWithoutGeometryOrFlat_when_queried_then_itIsNotThere)
{
    // 1. Arrange
    SimpleBody empty;
    SimpleBody flat;
    placeSphere(flat);
    flat.setScale(Vector3Dd(1, 1, 0));
    RayHit untouched(RayHit::DETAIL_ALL);

    for ( SimpleBody* body : { &empty, &flat } ) {
        RayHit hit;

        // Action
        bool found = body->doIntersectionFirstHit(down(), &hit);
        int invisibility = body->computeQuantitativeInvisibility(
            Vector3Dd(0, 0, 10), Vector3Dd(0, 0, -10));
        body->doExtraInformation(down(), 1, &untouched);
        body->doExtraInformation(down(), 1, nullptr);

        // Assert
        EXPECT_FALSE(found);
        EXPECT_EQ(0, invisibility);
        EXPECT_EQ(-1, untouched.getMaterialIndex());
        EXPECT_EQ(nullptr, untouched.getRay());
    }
}

TEST(SimpleBodyTest, given_aPlacedBody_when_itHidesAPoint_then_theInvisibilityIsTheOneOfItsGeometry)
{
    // 1. Arrange
    // Only the boundary representations count the surfaces that hide a point
    std::unique_ptr<PolyhedralBoundedSolid> box(
        Box(2, 2, 2).exportToPolyhedralBoundedSolid());
    SimpleBody decomposed;
    decomposed.setGeometryReference(box.get());
    decomposed.setScale(Vector3Dd(1, 1, 2));
    decomposed.setPosition(Vector3Dd(20, 0, 0));
    SimpleBody affine;
    affine.setGeometryReference(box.get());
    affine.setAffinePlacement(decomposed.getAffinePlacement(),
        decomposed.getAffinePlacement().inverse());
    int alone = box->computeQuantitativeInvisibility(
        Vector3Dd(0.1, 0.2, 5), Vector3Dd(0.1, 0.2, -5));

    for ( SimpleBody* body : { &decomposed, &affine } ) {
        // Action
        int hidden = body->computeQuantitativeInvisibility(
            Vector3Dd(20.1, 0.2, 10), Vector3Dd(20.1, 0.2, -10));
        int visible = body->computeQuantitativeInvisibility(
            Vector3Dd(0.1, 0.2, 10), Vector3Dd(0.1, 0.2, -10));

        // Assert
        EXPECT_GT(alone, 0);
        EXPECT_EQ(alone, hidden);
        EXPECT_EQ(0, visible);
    }
}

TEST(SimpleBodyTest, given_aHitWithoutRay_when_extraInformationIsAsked_then_givesTheAppearanceOfTheBody)
{
    // 1. Arrange
    SimpleBody body;
    placeSphere(body);
    SimpleMaterial material;
    RGBImageUncompressed* texture = new RGBImageUncompressed();
    NormalMap* normalMap = new NormalMap();
    normalMap->init(2, 2);
    body.setMaterialReference(&material);
    body.setTexture(texture);
    body.setNormalMap(normalMap);
    RayHit hit(RayHit::DETAIL_ALL);

    // Action
    body.doExtraInformation(down(), 1, &hit);
    SurfaceAppearance appearance = body.getAppearance(hit.getMaterialIndex());

    // Assert
    EXPECT_EQ(&material, appearance.getMaterial());
    EXPECT_EQ(texture, appearance.getTexture());
    EXPECT_EQ(normalMap, appearance.getNormalMap());
    EXPECT_EQ(nullptr, hit.getRay());
}

TEST(SimpleBodyTest, given_anAppearance_when_set_then_isReturnedAndChangesTheVersion)
{
    // 1. Arrange
    // C++ note: the body owns the material, and the test the other two
    RGBImageUncompressed texture;
    NormalMap normalMap;
    normalMap.init(3, 2);
    SimpleBody body;
    placeSphere(body);
    SimpleMaterial* material = new SimpleMaterial();
    long long before = body.getModificationVersion();

    // Action
    body.setMaterial(material);
    body.setTextureReference(&texture);
    body.setNormalMapReference(&normalMap);
    long long after = body.getModificationVersion();
    ASSERT_NE(nullptr, body.getNormalMapRgb());
    int encodedXSize = body.getNormalMapRgb()->getXSize();
    int encodedYSize = body.getNormalMapRgb()->getYSize();
    body.setNormalMapReference(nullptr);
    RGBImageUncompressed* removedByReference = body.getNormalMapRgb();
    body.setNormalMap(new NormalMap(normalMap));
    body.setNormalMap(nullptr);

    // Assert
    EXPECT_EQ(material, body.getMaterial());
    EXPECT_EQ((Material*)material, body.getSurfaceMaterial());
    EXPECT_EQ(&texture, body.getTexture());
    EXPECT_EQ(before + 3, after);
    EXPECT_EQ(3, encodedXSize);
    EXPECT_EQ(2, encodedYSize);
    EXPECT_EQ(nullptr, removedByReference);
    EXPECT_EQ(nullptr, body.getNormalMap());
    EXPECT_EQ(nullptr, body.getNormalMapRgb());
}

TEST(SimpleBodyTest, given_theInverseRotation_when_set_then_theRotationFollowsIt)
{
    // 1. Arrange
    SimpleBody body;
    placeSphere(body);
    Matrix4x4d rotation = Matrix4x4d().axisRotation(0.7, 1, 2, 3);

    // Action
    body.setRotationInverse(rotation.inverse());

    // Assert
    Vector3Dd p(1, -2, 0.5);
    expectVector(rotation.multiply(p), body.getRotation().multiply(p));
    expectVector(p, body.getRotationInverse().multiply(rotation.multiply(p)));
    expectVector(rotation.multiply(p), body.getTransformationMatrix().multiply(p));
}

TEST(SimpleBodyTest, given_anAffinePlacement_when_decomposedEditionIsTried_then_failsUntilItIsReset)
{
    // 1. Arrange
    SimpleBody body;
    placeSphere(body);
    Matrix4x4d shear = shearedBy(0.5);

    // Action
    AffinePlacementStatus rejected = body.setAffinePlacement(shear, shear);
    bool decomposedAfterRejection = body.supportsDecomposedPlacement();
    AffinePlacementStatus accepted = body.setAffinePlacement(shear, shearedBy(-0.5));
    bool decomposedAfterPlacement = body.supportsDecomposedPlacement();

    // Assert
    EXPECT_NE(AffinePlacementStatus::Valid, rejected);
    EXPECT_TRUE(decomposedAfterRejection);
    EXPECT_EQ(AffinePlacementStatus::Valid, accepted);
    EXPECT_FALSE(decomposedAfterPlacement);
    EXPECT_THROW(body.getRotation(), java::IllegalStateException);
    EXPECT_THROW(body.getRotationInverse(), java::IllegalStateException);
    EXPECT_THROW(body.getScale(), java::IllegalStateException);
    EXPECT_THROW(body.setRotation(shear), java::IllegalStateException);
    EXPECT_THROW(body.setRotationInverse(shear), java::IllegalStateException);
    EXPECT_THROW(body.setScale(Vector3Dd(1, 1, 1)), java::IllegalStateException);

    body.resetAffinePlacement();
    EXPECT_TRUE(body.supportsDecomposedPlacement());
    expectVector(Vector3Dd(1, 1, 1), body.getScale());
    expectVector(Vector3Dd(1, 2, 3),
        body.getTransformationMatrix().multiply(Vector3Dd(1, 2, 3)));
}

TEST(SimpleBodyTest, given_anAffinePlacement_when_thePositionIsSet_then_onlyTheTranslationChanges)
{
    // 1. Arrange
    SimpleBody body;
    placeSphere(body);
    body.setAffinePlacement(shearedBy(0.5), shearedBy(-0.5));

    // Action
    body.setPosition(Vector3Dd(4, 5, 6));

    // Assert
    expectVector(Vector3Dd(4, 5, 6), body.getPosition());
    expectVector(Vector3Dd(4.5, 6, 6),
        body.getTransformationMatrix().multiply(Vector3Dd(0, 1, 0)));
    EXPECT_THROW(body.setPosition(Vector3Dd(java::Double::NaN, 0, 0)),
        java::IllegalStateException);
    expectVector(Vector3Dd(4, 5, 6), body.getPosition());
}

TEST(SimpleBodyTest, given_wrongDecomposedPlacements_when_queried_then_theirStatusIsReported)
{
    // 1. Arrange
    // C++ note: the outputs are matrices, which must not change
    Matrix4x4d forward = shearedBy(7);
    Matrix4x4d inverse = shearedBy(8);
    SimpleBody infinite;
    placeSphere(infinite);
    infinite.setPosition(Vector3Dd(0, java::Double::POSITIVE_INFINITY, 0));
    SimpleBody flat;
    placeSphere(flat);
    flat.setScale(Vector3Dd(0, 1, 1));
    SimpleBody almostFlat;
    placeSphere(almostFlat);
    almostFlat.setScale(Vector3Dd(1e-20, 1, 1));
    SimpleBody notARotation;
    placeSphere(notARotation);
    notARotation.setRotation(shearedBy(0.5));

    // Action
    AffinePlacementStatus infiniteStatus = infinite.queryAffinePlacement(forward, inverse);
    AffinePlacementStatus flatStatus = flat.queryAffinePlacement(forward, inverse);
    AffinePlacementStatus almostFlatStatus = almostFlat.queryAffinePlacement(forward, inverse);
    AffinePlacementStatus shearStatus = notARotation.queryAffinePlacement(forward, inverse);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Invalid, infiniteStatus);
    EXPECT_EQ(AffinePlacementStatus::Invalid, flatStatus);
    EXPECT_EQ(AffinePlacementStatus::Indeterminate, almostFlatStatus);
    EXPECT_EQ(AffinePlacementStatus::Indeterminate, shearStatus);
    EXPECT_EQ(7, forward.get(0, 1));
    EXPECT_EQ(8, inverse.get(0, 1));
}
