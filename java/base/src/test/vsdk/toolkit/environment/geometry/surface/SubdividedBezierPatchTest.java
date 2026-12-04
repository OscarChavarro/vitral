package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatchTest.cpp`;
each test method has the name of its cpp test.
*/
class SubdividedBezierPatchTest
{
    // Control net over x = i, y = j, so the patch's x and y are 3u and 3v.
    private static void curvedNet(Vector3Dd[][] net)
    {
        for ( int i = 0; i < 4; ++i ) {
            for ( int j = 0; j < 4; ++j ) net[i][j] = new Vector3Dd(i, j, 0.6*Math.sin(1.3*i + 0.8*j));
        }
    }

    @Test
    void EverySubdivisionApproachesTheBezierSurface()
    {
        // 1. Arrange
        Vector3Dd[][] net = new Vector3Dd[4][4];
        curvedNet(net);
        final BezierPatchSubdivision[] kinds = {BezierPatchSubdivision.UniformGrid,
            BezierPatchSubdivision.PrecomputedGrid, BezierPatchSubdivision.Adaptive,
            BezierPatchSubdivision.AdaptiveTree, BezierPatchSubdivision.SmoothGrid};
        final int[] steps = {16, 16, 4, 4, 16};

        for ( int k = 0; k < 5; ++k ) {
            final SubdividedBezierPatch patch = new SubdividedBezierPatch(kinds[k], steps[k], steps[k], 0.001, net);

            for ( int s = 0; s < 25; ++s ) {
                final double x = 0.3 + 0.1*s, y = 2.7 - 0.09*s;
                final Ray ray = Ray.fromAffine(new Vector3Dd(x, y, 5), new Vector3Dd(0, 0, -1));
                RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

                // Action
                final RayFirstHitStatus hitStatus =
                    patch.queryFirstHit(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), hit);
                final double exact = patch.evaluate(x/3, y/3).z();

                // Assert
                assertThat(hitStatus).as(k + " " + s).isEqualTo(RayFirstHitStatus.Hit);
                expectNear(hit.point.z(), exact, 0.02, k + " " + s);
                // Normals face the u x v side, here +z; the PovRay smooth
                // interpolation can tilt them far from the surface normal.
                assertThat(hit.normal.z()).as(k + " " + s)
                    .isGreaterThan(kinds[k] == BezierPatchSubdivision.SmoothGrid ? 0.0 : 0.5);
                expectNear(hit.normal.length(), 1, 1e-9);
            }
        }
    }

    @Test
    void OpenSurfaceCrossingsBoundsAndBudget()
    {
        // 1. Arrange
        Vector3Dd[][] net = new Vector3Dd[4][4];
        curvedNet(net);
        final SubdividedBezierPatch patch = new SubdividedBezierPatch(BezierPatchSubdivision.PrecomputedGrid, 8, 8, 0.1, net);
        final Ray ray = Ray.fromAffine(new Vector3Dd(1.4, 1.1, 5), new Vector3Dd(0, 0, -1));
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        RaySolidClassification classification = new RaySolidClassification();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT, false);

        GeometryBounds bounds = new GeometryBounds();
        double[] depths = new double[SubdividedBezierPatch.MAXIMUM_HITS];
        Vector3Dd[] points = new Vector3Dd[SubdividedBezierPatch.MAXIMUM_HITS];
        Vector3Dd[] normals = new Vector3Dd[SubdividedBezierPatch.MAXIMUM_HITS];

        // Action
        final RayCrossingSupport crossingSupport =
            patch.emitRayCrossings(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), crossings);
        final RaySolidQueryStatus status =
            patch.classifyRay(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), classification);
        final GeometryContainment containment = patch.classifyPoint(new Vector3Dd(1, 1, 0), 0);
        final RayFirstHitStatus firstHitStatus =
            patch.queryFirstHit(ray, new RayCrossingQuery(-1, Double.POSITIVE_INFINITY), hit);
        final RayFirstHitStatus secondHitStatus =
            patch.queryFirstHit(ray, new RayCrossingQuery(0, 1), hit);

        // Assert
        assertThat(crossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots).hasSize(1);
        assertThat(status).isEqualTo(RaySolidQueryStatus.Unsupported);
        assertThat(containment).isEqualTo(GeometryContainment.Unsupported);
        assertThat(firstHitStatus).isEqualTo(RayFirstHitStatus.Unsupported);
        assertThat(secondHitStatus).isEqualTo(RayFirstHitStatus.Miss);

        // Action
        patch.getBounds(bounds);
        for ( int i = 0; i < SubdividedBezierPatch.MAXIMUM_HITS; i++ ) {
            points[i] = new Vector3Dd();
            normals[i] = new Vector3Dd();
        }
        final int firstHitCount =
            patch.intersect(new Vector3Dd(1.4, 1.1, 5), new Vector3Dd(0, 0, -1), 0.001, 0, 32, depths, points, normals);
        // A spent budget stops the search.
        final int secondHitCount =
            patch.intersect(new Vector3Dd(1.4, 1.1, 5), new Vector3Dd(0, 0, -1), 0.001, 32, 32, depths, points, normals);

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        expectDoubleEq(bounds.getMaximum().x(), 3);
        expectDoubleEq(bounds.getMinimum().y(), 0);
        assertThat(firstHitCount).isEqualTo(1);
        assertThat(secondHitCount).isEqualTo(0);

        // Action
        Geometry copy = patch.copyGeometry();
        RayHit copied = new RayHit(RayHit.DETAIL_POINT, false);
        RayHit original = new RayHit(RayHit.DETAIL_POINT, false);
        final RayFirstHitStatus thirdHitStatus =
            copy.queryFirstHit(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), copied);
        final RayFirstHitStatus fourthHitStatus =
            patch.queryFirstHit(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), original);

        // Assert
        assertThat(thirdHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(fourthHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(copied.getHitDistance()).isEqualTo(original.getHitDistance());

        // Action / Assert
        assertThatThrownBy(() -> new SubdividedBezierPatch(BezierPatchSubdivision.UniformGrid, 0, 4, 0.1, net))
            .isInstanceOf(IllegalArgumentException.class);

        // Action
        net[2][1] = new Vector3Dd(Double.NaN, 0, 0);

        // Action / Assert
        assertThatThrownBy(() -> new SubdividedBezierPatch(BezierPatchSubdivision.Adaptive, 2, 2, 0.1, net))
            .isInstanceOf(IllegalArgumentException.class);
    }
}
