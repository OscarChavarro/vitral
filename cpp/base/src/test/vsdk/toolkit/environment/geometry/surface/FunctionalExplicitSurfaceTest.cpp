#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"

static const double EPSILON = 1e-9;

static void expectMinMax(const FunctionalExplicitSurface &surface, const double *expected) {
    double *minMax = surface.getMinMax();
    ASSERT_NE(nullptr, minMax);
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_NEAR(expected[i], minMax[i], EPSILON) << i;
    }
    delete[] minMax;
}

TEST(FunctionalExplicitSurfaceTest, given_aFunction_when_tessellated_then_theVertexesAreOnTheSurface) {
    // 1. Arrange
    static const double EXPECTED[6] = {-1, 0, -1, 3, 2, 3};
    FunctionalExplicitSurface surface("x*y/2");

    // Action
    surface.setBounds(-1, 0, -10, 3, 2, 10);
    surface.setTesselationHint(8, 4);
    TriangleMesh *mesh = surface.getInternalTriangleMesh();

    // Assert
    const java::ArrayList<double> &p = mesh->getVertexPositions();
    ASSERT_EQ(9*5, mesh->getNumVertices());
    EXPECT_EQ(2*8*4, mesh->getNumTriangles());
    for ( int i = 0; i < mesh->getNumVertices(); i++ ) {
        EXPECT_NEAR(-1 + 0.5*(i % 9), p.get(3*i), EPSILON);
        EXPECT_NEAR(0.5*(i / 9), p.get(3*i+1), EPSILON);
        EXPECT_NEAR(p.get(3*i)*p.get(3*i+1)/2, p.get(3*i+2), EPSILON);
        EXPECT_GT(mesh->getVertexNormals().get(3*i+2), 0);
    }
    expectMinMax(surface, EXPECTED);
    EXPECT_STREQ("x*y/2", surface.getFunctionExpression().c_str());
    EXPECT_EQ(8, surface.getTesselationHintX());
    EXPECT_EQ(4, surface.getTesselationHintY());
    EXPECT_EQ(-1, surface.getMinXBound());
    EXPECT_EQ(0, surface.getMinYBound());
    EXPECT_EQ(-10, surface.getMinZBound());
    EXPECT_EQ(3, surface.getMaxXBound());
    EXPECT_EQ(2, surface.getMaxYBound());
    EXPECT_EQ(10, surface.getMaxZBound());
}

TEST(FunctionalExplicitSurfaceTest, given_aFunctionOutOfTheBounds_when_tessellated_then_itIsCutAtThem) {
    // 1. Arrange
    static const double EXPECTED[6] = {-1, -1, -1, 1, 1, 1};

    // Action
    const FunctionalExplicitSurface surface("4*x");

    // Assert
    expectMinMax(surface, EXPECTED);
}

TEST(FunctionalExplicitSurfaceTest, given_aSurface_when_aRayHitsIt_then_itGivesThePointAndNormal) {
    // 1. Arrange
    FunctionalExplicitSurface surface("x/2");
    const Ray ray(Vector3Dd(0.3, 0.1, 5), Vector3Dd(0, 0, -1));
    const Ray away(Vector3Dd(0.3, 0.1, 5), Vector3Dd(0, 0, 1));
    RayHit hits[2];
    const Vector3Dd normal = Vector3Dd(-0.5, 0, 1).normalized();

    // Action
    const bool found = surface.doIntersectionFirstHit(ray, &hits[0]);
    Ray *hitRay = surface.doIntersectionFirstHit(ray);
    ASSERT_NE(nullptr, hitRay);
    surface.doExtraInformation(ray, hitRay->getT(), &hits[1]);

    // Assert
    EXPECT_TRUE(found);
    EXPECT_NEAR(4.85, hitRay->getT(), EPSILON);
    for ( int i = 0; i < 2; i++ ) {
        EXPECT_NEAR(0, Vector3Dd::distance(Vector3Dd(0.3, 0.1, 0.15), hits[i].getPoint()), EPSILON);
        EXPECT_NEAR(0, Vector3Dd::distance(normal, hits[i].getNormal()), EPSILON);
    }
    EXPECT_EQ(nullptr, surface.doIntersectionFirstHit(away));
    EXPECT_EQ(Geometry::LIMIT, surface.doContainmentTest(Vector3Dd(0, 0, 0.05), 0.1));
    EXPECT_EQ(Geometry::OUTSIDE, surface.doContainmentTest(Vector3Dd(0, 0, 0.5), 0.1));
    delete hitRay;
}

TEST(FunctionalExplicitSurfaceTest, given_aSurface_when_exportedToQuads_then_theyAreItsCells) {
    // 1. Arrange
    static const int EXPECTED[4] = {5, 6, 10, 9};
    FunctionalExplicitSurface surface("x+y");
    surface.setTesselationHint(3, 2);

    // Action
    QuadMesh *mesh = surface.exportToQuadMesh();

    // Assert
    ASSERT_NE(nullptr, mesh);
    EXPECT_EQ(12, mesh->getNumVertices());
    EXPECT_EQ(6, mesh->getNumQuads());
    EXPECT_TRUE(mesh->getVertexPositions().equals(surface.getInternalTriangleMesh()->getVertexPositions()));
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(EXPECTED[i], mesh->getQuadIndices().get(16 + i));
    }
    delete mesh;
}

TEST(FunctionalExplicitSurfaceTest, given_aWrongExpression_when_created_then_theSurfaceIsThePlaneZ0) {
    // 1. Arrange
    static const double EXPECTED[6] = {-1, -1, 0, 1, 1, 0};

    // Action
    const FunctionalExplicitSurface surface("x+*(y");

    // Assert
    expectMinMax(surface, EXPECTED);
}

TEST(FunctionalExplicitSurfaceTest, given_anUnknownVariable_when_created_then_thereIsNoSurface) {
    // 1. Arrange
    const Ray ray(Vector3Dd(0, 0, 5), Vector3Dd(0, 0, -1));

    // Action
    FunctionalExplicitSurface surface("x+w");

    // Assert
    EXPECT_EQ(nullptr, surface.exportToQuadMesh());
    EXPECT_EQ(nullptr, surface.doIntersectionFirstHit(ray));
}
