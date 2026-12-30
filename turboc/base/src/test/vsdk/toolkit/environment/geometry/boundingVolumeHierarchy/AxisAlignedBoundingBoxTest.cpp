#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

TEST(AxisAlignedBoundingBoxTest, ForwardSlabTestAgreesWithCachedReciprocals) {
    // 1. Arrange
    AxisAlignedBoundingBox box(Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
    const Vector3Dd origins[] = {
        Vector3Dd(-3, 0, 0), Vector3Dd(3, 0, 0), Vector3Dd(0, 0, 0),
        Vector3Dd(-3, 2, 0), Vector3Dd(-3, 1, 0), Vector3Dd(0, 0, 5)};
    const Vector3Dd directions[] = {
        Vector3Dd(1, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0),
        Vector3Dd(1, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0.1, 0.1, -1)};
    const BOOLEAN expected[] = {TRUE, FALSE, TRUE, FALSE, TRUE, TRUE};
    for (int i = 0; i < 6; i++) {
        Ray ray(origins[i], directions[i]);

        // Action
        const BOOLEAN crossed = box.intersectsRayForward(ray);
        const BOOLEAN crossedWithReciprocals = box.intersectsRayForward(ray, RaySlabReciprocals(directions[i]));

        // Assert
        EXPECT_EQ(expected[i], crossed);
        EXPECT_EQ(expected[i], crossedWithReciprocals);
    }
}

TEST(AxisAlignedBoundingBoxTest, BoundedSlabTestStopsAtMaximumParameter) {
    // 1. Arrange
    AxisAlignedBoundingBox box(Vector3Dd(2, -1, -1), Vector3Dd(4, 1, 1));
    Ray ray(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0));
    Ray backwards(Vector3Dd(0, 0, 0), Vector3Dd(-1, 0, 0));

    // Action
    const BOOLEAN withFarLimit = box.intersectsRayBefore(ray, 10.0);
    const BOOLEAN withLimitOnTheBox = box.intersectsRayBefore(ray, 2.0);
    const BOOLEAN withNearLimit = box.intersectsRayBefore(ray, 1.5);
    const BOOLEAN backwardsBefore = box.intersectsRayBefore(backwards, 10.0);
    const BOOLEAN backwardsForward = box.intersectsRayForward(backwards);

    // Assert
    EXPECT_TRUE(withFarLimit);
    EXPECT_TRUE(withLimitOnTheBox);
    EXPECT_FALSE(withNearLimit);
    EXPECT_FALSE(backwardsBefore);
    EXPECT_FALSE(backwardsForward);
}

TEST(AxisAlignedBoundingBoxTest, CombinationsAndUnboundedState) {
    // 1. Arrange
    AxisAlignedBoundingBox a(Vector3Dd(0, 0, 0), Vector3Dd(2, 2, 2));
    AxisAlignedBoundingBox b(Vector3Dd(1, -1, 1), Vector3Dd(3, 1, 4));

    // Action
    AxisAlignedBoundingBox u = a.enclosing(b);
    AxisAlignedBoundingBox n = a.intersection(b);
    const Vector3Dd centroid = a.centroid();
    const AxisAlignedBoundingBox expanded = AxisAlignedBoundingBox::empty().expandedBy(Vector3Dd(5, 6, 7));
    const BOOLEAN withinTolerance = a.containsPointWithTolerance(Vector3Dd(2.05, 1, 1), 0.1);
    const BOOLEAN beyondTolerance = a.containsPointWithTolerance(Vector3Dd(2.2, 1, 1), 0.1);

    // Assert
    EXPECT_EQ(Vector3Dd(0, -1, 0), u.getMin());
    EXPECT_EQ(Vector3Dd(3, 2, 4), u.getMax());
    EXPECT_EQ(Vector3Dd(1, 0, 1), n.getMin());
    EXPECT_EQ(Vector3Dd(2, 1, 2), n.getMax());
    EXPECT_EQ(Vector3Dd(1, 1, 1), centroid);
    EXPECT_DOUBLE_EQ(5.0, expanded.getMin().x());
    EXPECT_DOUBLE_EQ(2.0, b.extent(0));
    EXPECT_DOUBLE_EQ(3.0, b.extent(2));
    EXPECT_TRUE(AxisAlignedBoundingBox::unbounded().isUnbounded());
    EXPECT_FALSE(a.isUnbounded());
    EXPECT_TRUE(withinTolerance);
    EXPECT_FALSE(beyondTolerance);
}

TEST(AxisAlignedBoundingBoxTest, MeasuresMarginsCornersAndPlaneSides) {
    // 1. Arrange
    AxisAlignedBoundingBox b(Vector3Dd(1, -1, 1), Vector3Dd(3, 1, 4));
    AxisAlignedBoundingBox touching(Vector3Dd(3, 1, 4), Vector3Dd(5, 5, 5));
    AxisAlignedBoundingBox apart(Vector3Dd(3.5, 0, 0), Vector3Dd(5, 5, 5));

    // Action
    // Extents (2, 2, 3) at half: margins 1.25 (the minimum), 1.25 and 1.5
    AxisAlignedBoundingBox grown = b.expandedByRelativeMargin(0.5, 1.25);
    Vector3Dd c[8];
    b.corners(c);
    const double maximumExtent = b.maxExtent();
    const double otherMaximumExtent = AxisAlignedBoundingBox(Vector3Dd(0, 0, 0), Vector3Dd(2, 2, 1)).maxExtent();
    const BOOLEAN touchingIsDisjoint = b.isDisjointFrom(touching);
    const BOOLEAN apartIsDisjoint = b.isDisjointFrom(apart);
    const BOOLEAN apartIsDisjointReversed = apart.isDisjointFrom(b);
    const BOOLEAN behindTouchingPlane = b.isBehindPlane(Vector3Dd(1, 0, 0), -3.0);
    const BOOLEAN behindCuttingPlane = b.isBehindPlane(Vector3Dd(1, 0, 0), -2.5);
    const BOOLEAN behindOppositePlane = b.isBehindPlane(Vector3Dd(-1, 0, 0), 0.5);

    // Assert
    EXPECT_DOUBLE_EQ(3.0, maximumExtent);
    EXPECT_DOUBLE_EQ(2.0, otherMaximumExtent);

    EXPECT_EQ(Vector3Dd(-0.25, -2.25, -0.5), grown.getMin());
    EXPECT_EQ(Vector3Dd(4.25, 2.25, 5.5), grown.getMax());

    EXPECT_EQ(Vector3Dd(1, -1, 1), c[0]);
    EXPECT_EQ(Vector3Dd(3, -1, 1), c[1]);
    EXPECT_EQ(Vector3Dd(1, 1, 1), c[2]);
    EXPECT_EQ(Vector3Dd(3, 1, 4), c[7]);

    EXPECT_FALSE(touchingIsDisjoint);
    EXPECT_TRUE(apartIsDisjoint);
    EXPECT_TRUE(apartIsDisjointReversed);

    // Plane x = 3: the box lies on its back side, touching it
    EXPECT_TRUE(behindTouchingPlane);
    EXPECT_FALSE(behindCuttingPlane);
    EXPECT_TRUE(behindOppositePlane);
}

TEST(AxisAlignedBoundingBoxTest, ClipRaySegmentReturnsTheClippedInterval) {
    // 1. Arrange
    AxisAlignedBoundingBox box(Vector3Dd(2, -1, -1), Vector3Dd(4, 1, 1));
    Ray ray(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0));

    // Action
    double tMin = 0.0;
    double tMax = 10.0;
    const BOOLEAN clipped = box.clipRaySegment(ray, &tMin, &tMax, 0.0);

    // Assert
    EXPECT_TRUE(clipped);
    EXPECT_DOUBLE_EQ(2.0, tMin);
    EXPECT_DOUBLE_EQ(4.0, tMax);

    // Action
    tMin = 0.0;
    tMax = 1.5;
    const BOOLEAN clippedBeyondMaximum = box.clipRaySegment(ray, &tMin, &tMax, 0.0);

    // Assert
    EXPECT_FALSE(clippedBeyondMaximum);

    // Action
    // Inside the box the whole interval survives: not reported as a crossing
    tMin = 2.5;
    tMax = 3.0;
    const BOOLEAN clippedInside = box.clipRaySegment(ray, &tMin, &tMax, 0.0);

    // Assert
    EXPECT_FALSE(clippedInside);

    // Action
    // A zero direction component tests the origin against that slab
    Ray above(Vector3Dd(0, 2, 0), Vector3Dd(1, 0, 0));
    tMin = 0.0;
    tMax = 10.0;
    const BOOLEAN clippedAbove = box.clipRaySegment(above, &tMin, &tMax, 0.0);
    const BOOLEAN clippedWithoutMinimum = box.clipRaySegment(ray, (double *)NULL, &tMax, 0.0);

    // Assert
    EXPECT_FALSE(clippedAbove);
    EXPECT_FALSE(clippedWithoutMinimum);
}

TEST(AxisAlignedBoundingBoxTest, TransformedCornersEncloseThePlacedBox) {
    // 1. Arrange
    Matrix4x4d translation;
    translation = translation.translation(10, 0, 0);

    // Action
    AxisAlignedBoundingBox placed = AxisAlignedBoundingBox::fromTransformedCorners(
        Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1), &translation);
    AxisAlignedBoundingBox same = AxisAlignedBoundingBox::fromTransformedCorners(
        Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1), NULL);

    // Assert
    EXPECT_EQ(Vector3Dd(-1, -1, -1), same.getMin());
    EXPECT_FALSE(placed.isUnbounded());
    EXPECT_TRUE(placed.containsPointWithTolerance(placed.centroid(), 0.0));
    EXPECT_DOUBLE_EQ(2.0, placed.extent(0));
    EXPECT_DOUBLE_EQ(9.0, placed.getMin().x());
    EXPECT_DOUBLE_EQ(11.0, placed.getMax().x());
}

TEST(AxisAlignedBoundingBoxTest, FromGeometryBoundsKeepsOnlyFiniteBounds) {
    // 1. Arrange
    GeometryBounds finite;
    ASSERT_TRUE(finite.setFinite(Vector3Dd(-1, -2, -3), Vector3Dd(4, 5, 6)));

    // Action
    AxisAlignedBoundingBox box = AxisAlignedBoundingBox::fromGeometryBounds(finite);

    // Assert
    EXPECT_EQ(Vector3Dd(-1, -2, -3), box.getMin());
    EXPECT_EQ(Vector3Dd(4, 5, 6), box.getMax());

    // Action
    GeometryBounds other;
    other.setUnbounded();
    const AxisAlignedBoundingBox fromUnbounded = AxisAlignedBoundingBox::fromGeometryBounds(other);

    // Assert
    EXPECT_TRUE(fromUnbounded.isUnbounded());

    // Action
    other.setEmpty();
    const AxisAlignedBoundingBox fromEmpty = AxisAlignedBoundingBox::fromGeometryBounds(other);

    // Assert
    EXPECT_TRUE(fromEmpty.isUnbounded());

    // Action
    other.setIndeterminate();
    const AxisAlignedBoundingBox fromIndeterminate = AxisAlignedBoundingBox::fromGeometryBounds(other);

    // Assert
    EXPECT_TRUE(fromIndeterminate.isUnbounded());
}

VITRAL_TEST_MAIN()
