package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBoxTest.cpp`;
each test method has the name of its cpp test.
*/
class AxisAlignedBoundingBoxTest
{
    @Test
    void ForwardSlabTestAgreesWithCachedReciprocals()
    {
        // 1. Arrange
        AxisAlignedBoundingBox box = new AxisAlignedBoundingBox(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        final Vector3Dd[] origins = {
            new Vector3Dd(-3, 0, 0), new Vector3Dd(3, 0, 0), new Vector3Dd(0, 0, 0),
            new Vector3Dd(-3, 2, 0), new Vector3Dd(-3, 1, 0), new Vector3Dd(0, 0, 5)};
        final Vector3Dd[] directions = {
            new Vector3Dd(1, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0),
            new Vector3Dd(1, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0.1, 0.1, -1)};
        final boolean[] expected = {true, false, true, false, true, true};

        for ( int i = 0; i < 6; i++ ) {
            Ray ray = new Ray(origins[i], directions[i]);

            // Action
            final boolean firstHitFound = box.intersectsRayForward(ray);
            final boolean secondHitFound =
                box.intersectsRayForward(ray, new RaySlabReciprocals(directions[i]));

            // Assert
            assertThat(firstHitFound).as("" + i).isEqualTo(expected[i]);
            assertThat(secondHitFound).as("" + i).isEqualTo(expected[i]);
        }
    }

    @Test
    void BoundedSlabTestStopsAtMaximumParameter()
    {
        // 1. Arrange
        AxisAlignedBoundingBox box = new AxisAlignedBoundingBox(new Vector3Dd(2, -1, -1), new Vector3Dd(4, 1, 1));
        Ray ray = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0));
        Ray backwards = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(-1, 0, 0));

        // Action
        boolean firstHitFound = box.intersectsRayBefore(ray, 10.0);
        boolean secondHitFound = box.intersectsRayBefore(ray, 2.0);
        boolean thirdHitFound = box.intersectsRayBefore(ray, 1.5);
        boolean fourthHitFound = box.intersectsRayBefore(backwards, 10.0);
        boolean fifthHitFound = box.intersectsRayForward(backwards);

        // Assert
        assertThat(firstHitFound).isTrue();
        assertThat(secondHitFound).isTrue();
        assertThat(thirdHitFound).isFalse();
        assertThat(fourthHitFound).isFalse();
        assertThat(fifthHitFound).isFalse();
    }

    @Test
    void CombinationsAndUnboundedState()
    {
        // 1. Arrange
        AxisAlignedBoundingBox a = new AxisAlignedBoundingBox(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 2));
        AxisAlignedBoundingBox b = new AxisAlignedBoundingBox(new Vector3Dd(1, -1, 1), new Vector3Dd(3, 1, 4));

        // Action
        AxisAlignedBoundingBox u = a.enclosing(b);

        // Assert
        assertThat(u.getMin()).isEqualTo(new Vector3Dd(0, -1, 0));
        assertThat(u.getMax()).isEqualTo(new Vector3Dd(3, 2, 4));

        // Action
        AxisAlignedBoundingBox n = a.intersection(b);
        Vector3Dd centroid = a.centroid();
        AxisAlignedBoundingBox expandedBy =
            AxisAlignedBoundingBox.empty().expandedBy(new Vector3Dd(5, 6, 7));
        double firstExtent = b.extent(0);
        double secondExtent = b.extent(2);
        AxisAlignedBoundingBox unbounded = AxisAlignedBoundingBox.unbounded();
        boolean isFirstContained = a.containsPointWithTolerance(new Vector3Dd(2.05, 1, 1), 0.1);
        boolean isSecondContained = a.containsPointWithTolerance(new Vector3Dd(2.2, 1, 1), 0.1);

        // Assert
        assertThat(n.getMin()).isEqualTo(new Vector3Dd(1, 0, 1));
        assertThat(n.getMax()).isEqualTo(new Vector3Dd(2, 1, 2));
        assertThat(centroid).isEqualTo(new Vector3Dd(1, 1, 1));
        expectDoubleEq(5.0, expandedBy.getMin().x());
        expectDoubleEq(2.0, firstExtent);
        expectDoubleEq(3.0, secondExtent);
        assertThat(unbounded.isUnbounded()).isTrue();
        assertThat(a.isUnbounded()).isFalse();
        assertThat(isFirstContained).isTrue();
        assertThat(isSecondContained).isFalse();
    }

    @Test
    void MeasuresMarginsCornersAndPlaneSides()
    {
        // 1. Arrange
        AxisAlignedBoundingBox b = new AxisAlignedBoundingBox(new Vector3Dd(1, -1, 1), new Vector3Dd(3, 1, 4));

        Vector3Dd[] c = new Vector3Dd[8];

        // Action
        double firstMaxExtent = b.maxExtent();
        double secondMaxExtent =
            new AxisAlignedBoundingBox(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 1)).maxExtent();

        // Extents (2, 2, 3) at half: margins 1.25 (the minimum), 1.25 and 1.5
        AxisAlignedBoundingBox grown = b.expandedByRelativeMargin(0.5, 1.25);

        // Assert
        expectDoubleEq(3.0, firstMaxExtent);
        expectDoubleEq(2.0, secondMaxExtent);
        assertThat(grown.getMin()).isEqualTo(new Vector3Dd(-0.25, -2.25, -0.5));
        assertThat(grown.getMax()).isEqualTo(new Vector3Dd(4.25, 2.25, 5.5));

        // Action
        b.corners(c);

        AxisAlignedBoundingBox touching = new AxisAlignedBoundingBox(new Vector3Dd(3, 1, 4), new Vector3Dd(5, 5, 5));
        AxisAlignedBoundingBox apart = new AxisAlignedBoundingBox(new Vector3Dd(3.5, 0, 0), new Vector3Dd(5, 5, 5));
        boolean touchingDisjointFrom = b.isDisjointFrom(touching);
        boolean apartDisjointFrom = b.isDisjointFrom(apart);
        boolean bDisjointFrom = apart.isDisjointFrom(b);

        // Assert
        assertThat(c[0]).isEqualTo(new Vector3Dd(1, -1, 1));
        assertThat(c[1]).isEqualTo(new Vector3Dd(3, -1, 1));
        assertThat(c[2]).isEqualTo(new Vector3Dd(1, 1, 1));
        assertThat(c[7]).isEqualTo(new Vector3Dd(3, 1, 4));
        assertThat(touchingDisjointFrom).isFalse();
        assertThat(apartDisjointFrom).isTrue();
        assertThat(bDisjointFrom).isTrue();

        // Plane x = 3: the box lies on its back side, touching it
        assertThat(b.isBehindPlane(new Vector3Dd(1, 0, 0), -3.0)).isTrue();
        assertThat(b.isBehindPlane(new Vector3Dd(1, 0, 0), -2.5)).isFalse();
        assertThat(b.isBehindPlane(new Vector3Dd(-1, 0, 0), 0.5)).isTrue();
    }

    @Test
    void ClipRaySegmentReturnsTheClippedInterval()
    {
        // 1. Arrange
        AxisAlignedBoundingBox box = new AxisAlignedBoundingBox(new Vector3Dd(2, -1, -1), new Vector3Dd(4, 1, 1));
        Ray ray = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0));

        double[] tMin = {0.0};
        double[] tMax = {10.0};

        // Action
        boolean firstSegmentClipped = box.clipRaySegment(ray, tMin, tMax, 0.0);

        // Assert
        assertThat(firstSegmentClipped).isTrue();
        expectDoubleEq(2.0, tMin[0]);
        expectDoubleEq(4.0, tMax[0]);

        // Action
        tMin[0] = 0.0;
        tMax[0] = 1.5;
        boolean secondSegmentClipped = box.clipRaySegment(ray, tMin, tMax, 0.0);

        // Inside the box the whole interval survives: not reported as a crossing
        tMin[0] = 2.5;
        tMax[0] = 3.0;
        boolean thirdSegmentClipped = box.clipRaySegment(ray, tMin, tMax, 0.0);

        // A zero direction component tests the origin against that slab
        Ray above = new Ray(new Vector3Dd(0, 2, 0), new Vector3Dd(1, 0, 0));
        tMin[0] = 0.0;
        tMax[0] = 10.0;
        boolean fourthSegmentClipped = box.clipRaySegment(above, tMin, tMax, 0.0);
        boolean fifthSegmentClipped = box.clipRaySegment(ray, null, tMax, 0.0);

        // Assert
        assertThat(secondSegmentClipped).isFalse();
        assertThat(thirdSegmentClipped).isFalse();
        assertThat(fourthSegmentClipped).isFalse();
        assertThat(fifthSegmentClipped).isFalse();
    }

    @Test
    void TransformedCornersEncloseThePlacedBox()
    {
        // 1. Arrange
        Matrix4x4d translation = new Matrix4x4d();
        translation = translation.translation(10, 0, 0);

        // Action
        AxisAlignedBoundingBox placed = AxisAlignedBoundingBox.fromTransformedCorners(
            new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1), translation);
        AxisAlignedBoundingBox same = AxisAlignedBoundingBox.fromTransformedCorners(
            new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1), null);

        // Assert
        assertThat(same.getMin()).isEqualTo(new Vector3Dd(-1, -1, -1));
        assertThat(placed.isUnbounded()).isFalse();

        // Action
        boolean isContained = placed.containsPointWithTolerance(placed.centroid(), 0.0);
        double extent = placed.extent(0);

        // Assert
        assertThat(isContained).isTrue();
        expectDoubleEq(2.0, extent);
        expectDoubleEq(9.0, placed.getMin().x());
        expectDoubleEq(11.0, placed.getMax().x());
    }

    @Test
    void FromGeometryBoundsKeepsOnlyFiniteBounds()
    {
        // 1. Arrange
        GeometryBounds finite = new GeometryBounds();
        boolean finiteSet = finite.setFinite(new Vector3Dd(-1, -2, -3), new Vector3Dd(4, 5, 6));
        GeometryBounds other = new GeometryBounds();

        // Action
        AxisAlignedBoundingBox box = AxisAlignedBoundingBox.fromGeometryBounds(finite);
        other.setUnbounded();
        AxisAlignedBoundingBox firstBox =
            AxisAlignedBoundingBox.fromGeometryBounds(other);
        other.setEmpty();
        AxisAlignedBoundingBox secondBox =
            AxisAlignedBoundingBox.fromGeometryBounds(other);
        other.setIndeterminate();
        AxisAlignedBoundingBox thirdBox =
            AxisAlignedBoundingBox.fromGeometryBounds(other);

        // Assert
        assertThat(finiteSet).isTrue();
        assertThat(box.getMin()).isEqualTo(new Vector3Dd(-1, -2, -3));
        assertThat(box.getMax()).isEqualTo(new Vector3Dd(4, 5, 6));
        assertThat(firstBox.isUnbounded()).isTrue();
        assertThat(secondBox.isUnbounded()).isTrue();
        assertThat(thirdBox.isUnbounded()).isTrue();
    }
}
