#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"

// PlanarFace is exercised here with no material, solver element or
// application header: a face is built from positions only

static PlanarFace
triangle() {
    const Vector3Dd p[3] = {Vector3Dd(0, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 2, 0)};
    return PlanarFace(3, p);
}

static PlanarFace
square() {
    const Vector3Dd p[4] = {Vector3Dd(0, 0, 1), Vector3Dd(1, 0, 1), Vector3Dd(1, 1, 1), Vector3Dd(0, 1, 1)};
    return PlanarFace(4, p);
}

// A trapezoid: an irregular quadrilateral, whose Jacobian is not constant
static PlanarFace
trapezoid() {
    const Vector3Dd p[4] = {Vector3Dd(0, 0, 0), Vector3Dd(4, 0, 0), Vector3Dd(3, 2, 0), Vector3Dd(1, 2, 0)};
    return PlanarFace(4, p);
}

static void
expectPoint(double x, double y, double z, const Vector3Dd &p, double tolerance) {
    EXPECT_NEAR(x, p.x(), tolerance);
    EXPECT_NEAR(y, p.y(), tolerance);
    EXPECT_NEAR(z, p.z(), tolerance);
}

// C++ port note: the IsTriviallyCopyable case of the cpp port
// (std::is_trivially_copyable<PlanarFace>) needs <type_traits> (C++11), that
// the compilers of the turboc port lack, so it is not ported

TEST(PlanarFaceTest, TriangleGeometry) {
    // Action
    const PlanarFace face = triangle();

    // Assert
    ASSERT_TRUE(face.isValid());
    EXPECT_EQ(3, face.getNumberOfVertices());
    EXPECT_FLOAT_EQ(2.0, face.getArea());
    expectPoint(0, 0, 1, face.getNormal(), 0.0);
    EXPECT_FLOAT_EQ(0.0, face.getPlaneConstant());
    EXPECT_EQ(2, face.getDominantAxis());
    EXPECT_FALSE(face.hasJacobian());
    expectPoint(2.0 / 3.0, 2.0 / 3.0, 0, face.getMidPoint(), 1e-6);
}

TEST(PlanarFaceTest, ParallelogramHasNoJacobian) {
    // Action
    const PlanarFace face = square();
    const double distance = face.planeDistance(Vector3Dd(0.3, 0.7, 1.0));

    // Assert
    ASSERT_TRUE(face.isValid());
    EXPECT_FLOAT_EQ(1.0, face.getArea());
    EXPECT_FALSE(face.hasJacobian());
    EXPECT_FLOAT_EQ(-1.0, face.getPlaneConstant());
    EXPECT_FLOAT_EQ(0.0, distance);
}

TEST(PlanarFaceTest, IrregularQuadrilateralAreaAndJacobian) {
    // Action
    const PlanarFace face = trapezoid();

    // Assert
    ASSERT_TRUE(face.isValid());
    EXPECT_FLOAT_EQ(6.0, face.getArea());
    ASSERT_TRUE(face.hasJacobian());
    EXPECT_FLOAT_EQ(face.getArea(), face.getJacobianA() + 0.5 * (face.getJacobianB() + face.getJacobianC()));
}

TEST(PlanarFaceTest, ParametersInvertTheMapping) {
    // 1. Arrange
    const PlanarFace faces[3] = {triangle(), square(), trapezoid()};
    int i;
    for ( i = 0; i < 3; i++ ) {
        const PlanarFace &face = faces[i];

        // Action
        const Vector3Dd p = face.pointAt(0.25, 0.375);
        double u;
        double v;
        const BOOLEAN inside = face.parameters(p, &u, &v);

        // Assert
        EXPECT_TRUE(inside);
        EXPECT_NEAR(0.25, u, 1e-5);
        EXPECT_NEAR(0.375, v, 1e-5);
    }
}

TEST(PlanarFaceTest, PointsOutsideAreReportedOutside) {
    // 1. Arrange
    double u;
    double v;

    // Action
    const BOOLEAN insideTriangle = triangle().parameters(Vector3Dd(1.5, 1.5, 0), &u, &v);
    const BOOLEAN insideSquare = square().parameters(Vector3Dd(1.5, 0.5, 1), &u, &v);
    const BOOLEAN insideTrapezoid = trapezoid().parameters(Vector3Dd(0.2, 1.8, 0), &u, &v);

    // Assert
    EXPECT_FALSE(insideTriangle);
    EXPECT_FALSE(insideSquare);
    EXPECT_FALSE(insideTrapezoid);
}

TEST(PlanarFaceTest, UniformMappingPreservesArea) {
    // 1. Arrange
    const PlanarFace face = trapezoid();

    // Action
    // The line of uniform u = 0.5 splits the area in two equal halves: by
    // symmetry of the trapezoid it is the vertical line x = 2
    const Vector3Dd bottom = face.uniformPointAt(0.5, 0.0);
    const Vector3Dd top = face.uniformPointAt(0.5, 1.0);

    // Assert
    EXPECT_NEAR(2.0, bottom.x(), 1e-5);
    EXPECT_NEAR(2.0, top.x(), 1e-5);

    // Action
    // The line of uniform v = 0.5 leaves half of the area (3) under it: the
    // trapezoid of height h under it has area (4 + (4 - h)) h / 2 = 3
    const Vector3Dd middle = face.uniformPointAt(0.5, 0.5);
    const double h = 4.0 - ((double)(Math::sqrt(10.0)));

    // Assert
    EXPECT_NEAR(h, middle.y(), 1e-5);

    // Action
    double u;
    double v;
    const BOOLEAN inside = face.uniformParameters(face.uniformPointAt(0.3, 0.6), &u, &v);

    // Assert
    EXPECT_TRUE(inside);
    EXPECT_NEAR(0.3, u, 1e-5);
    EXPECT_NEAR(0.6, v, 1e-5);
}

TEST(PlanarFaceTest, RayHit) {
    // 1. Arrange
    const PlanarFace face = square();
    const Vector3Dd origin(0.5, 0.25, 3.0);

    // Action
    double normalDotDirection;
    const PlanarFace::Side::Value side = face.sideFacing(Vector3Dd(0, 0, -1), &normalDotDirection);

    // Assert
    EXPECT_EQ(PlanarFace::Side::FRONT, side);

    // Action
    const double t = face.planeHitParameter(origin, normalDotDirection);

    // Assert
    EXPECT_FLOAT_EQ(2.0, t);

    // Action
    double u;
    double v;
    const BOOLEAN inside = face.parameters(Vector3Dd(0.5, 0.25, 1.0), &u, &v);

    // Assert
    EXPECT_TRUE(inside);
    EXPECT_NEAR(0.5, u, 1e-6);
    EXPECT_NEAR(0.25, v, 1e-6);

    // Action
    const PlanarFace::Side::Value sideFromBehind = face.sideFacing(Vector3Dd(0, 0, 1), &normalDotDirection);
    const PlanarFace::Side::Value sideOfParallel = face.sideFacing(Vector3Dd(1, 0, 0), &normalDotDirection);

    // Assert
    EXPECT_EQ(PlanarFace::Side::BACK, sideFromBehind);
    EXPECT_EQ(PlanarFace::Side::PARALLEL, sideOfParallel);
}

TEST(PlanarFaceTest, RayHitInOneCall) {
    // 1. Arrange
    const PlanarFace face = square();
    const Vector3Dd origin(0.5, 0.25, 3.0);
    const Vector3Dd down(0, 0, -1);

    // Action
    PlanarFace::RayHit hit;
    const BOOLEAN found = face.rayHit(origin, down, TRUE, FALSE, 0.0, 10.0, &hit);

    // Assert
    ASSERT_TRUE(found);
    EXPECT_EQ(PlanarFace::Side::FRONT, hit.getSide());
    EXPECT_FLOAT_EQ(2.0, hit.getDistance());
    EXPECT_FLOAT_EQ(0.5, hit.getPointX());
    EXPECT_FLOAT_EQ(0.25, hit.getPointY());
    EXPECT_FLOAT_EQ(1.0, hit.getPointZ());
    EXPECT_NEAR(0.5, hit.getU(), 1e-6);
    EXPECT_NEAR(0.25, hit.getV(), 1e-6);

    // Action
    // Same answers as the separate calls
    double normalDotDirection;
    face.sideFacing(down, &normalDotDirection);

    // Assert
    EXPECT_EQ(face.planeHitParameter(origin, normalDotDirection), hit.getDistance());

    // Action
    const BOOLEAN withBackOnly = face.rayHit(origin, down, FALSE, TRUE, 0.0, 10.0, &hit);
    const BOOLEAN withNearEnd = face.rayHit(origin, down, TRUE, FALSE, 0.0, 1.5, &hit);
    const BOOLEAN withFarStart = face.rayHit(origin, down, TRUE, FALSE, 2.5, 10.0, &hit);
    const BOOLEAN withParallelRay = face.rayHit(origin, Vector3Dd(1, 0, 0), TRUE, TRUE, 0.0, 10.0, &hit);
    const BOOLEAN withOutsideRay = face.rayHit(Vector3Dd(5.0, 0.25, 3.0), down, TRUE, FALSE, 0.0, 10.0, &hit);

    // Assert
    EXPECT_FALSE(withBackOnly);     // Front side not accepted
    EXPECT_FALSE(withNearEnd);      // Too far
    EXPECT_FALSE(withFarStart);     // Too close
    EXPECT_FALSE(withParallelRay); // Parallel
    EXPECT_FALSE(withOutsideRay); // Outside

    // Action
    const BOOLEAN foundFromBehind = face.rayHit(Vector3Dd(0.5, 0.25, -1.0), Vector3Dd(0, 0, 1), FALSE, TRUE, 0.0, 10.0, &hit);

    // Assert
    ASSERT_TRUE(foundFromBehind);
    EXPECT_EQ(PlanarFace::Side::BACK, hit.getSide());
}

TEST(PlanarFaceTest, Facing) {
    // 1. Arrange
    const Vector3Dd floor[4] = {Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(1, 1, 0), Vector3Dd(0, 1, 0)};
    const Vector3Dd ceiling[4] = {Vector3Dd(0, 0, 1), Vector3Dd(0, 1, 1), Vector3Dd(1, 1, 1), Vector3Dd(1, 0, 1)};
    const Vector3Dd above[4] = {Vector3Dd(0, 0, 2), Vector3Dd(1, 0, 2), Vector3Dd(1, 1, 2), Vector3Dd(0, 1, 2)};
    const PlanarFace floorFace(4, floor);
    const PlanarFace ceilingFace(4, ceiling);
    const PlanarFace aboveFace(4, above);

    // Action
    const BOOLEAN facingOpposite = floorFace.facing(ceilingFace);
    const BOOLEAN facingSameOrientation = floorFace.facing(aboveFace);
    const BOOLEAN facingCoplanar = floorFace.facing(floorFace);

    // Assert
    EXPECT_TRUE(facingOpposite);
    EXPECT_FALSE(facingSameOrientation); // Same orientation: one is behind the other
    EXPECT_FALSE(facingCoplanar);  // Coplanar
}

TEST(PlanarFaceTest, InvalidFaces) {
    // 1. Arrange
    const Vector3Dd collinear[3] = {Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(2, 0, 0)};
    const Vector3Dd pentagon[5] = {Vector3Dd(), Vector3Dd(), Vector3Dd(), Vector3Dd(), Vector3Dd()};

    // Action
    const PlanarFace degenerate = PlanarFace(3, collinear);
    const PlanarFace unsupported = PlanarFace(5, pentagon);

    // Assert
    EXPECT_EQ(PlanarFace::BuildStatus::DEGENERATE_NORMAL, degenerate.getStatus());
    EXPECT_EQ(PlanarFace::BuildStatus::UNSUPPORTED_VERTEX_COUNT, unsupported.getStatus());
    EXPECT_FALSE(PlanarFace().isValid());
}

VITRAL_TEST_MAIN()
