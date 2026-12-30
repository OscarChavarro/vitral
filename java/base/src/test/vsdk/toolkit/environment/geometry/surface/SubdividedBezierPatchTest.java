package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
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
                expectNear(hit.getPoint().z(), exact, 0.02, k + " " + s);
                // Normals face the u x v side, here +z; the PovRay smooth
                // interpolation can tilt them far from the surface normal.
                assertThat(hit.getNormal().z()).as(k + " " + s)
                    .isGreaterThan(kinds[k] == BezierPatchSubdivision.SmoothGrid ? 0.0 : 0.5);
                expectNear(hit.getNormal().length(), 1, 1e-9);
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

    private static final BezierPatchSubdivision[] ALL_SUBDIVISIONS = {BezierPatchSubdivision.UniformGrid,
        BezierPatchSubdivision.PrecomputedGrid, BezierPatchSubdivision.Adaptive,
        BezierPatchSubdivision.AdaptiveTree, BezierPatchSubdivision.SmoothGrid};
    private static final int[] ALL_STEPS = {16, 16, 4, 4, 16};

    // Turns the axes: x to y, y to z and z to x
    private static Vector3Dd turned(Vector3Dd v, int turns)
    {
        return turns == 0 ? v : turned(new Vector3Dd(v.z(), v.x(), v.y()), turns - 1);
    }

    @Test
    void given_aPatchTurnedToOtherAxis_when_hit_then_theHitIsTurnedToo()
    {
        // 1. Arrange
        Vector3Dd[][] net = new Vector3Dd[4][4];
        curvedNet(net);

        for ( int k = 0; k < 5; ++k ) {
            final SubdividedBezierPatch patch =
                new SubdividedBezierPatch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], ALL_STEPS[k], 0.001, net);
            for ( int turns = 1; turns < 3; ++turns ) {
                Vector3Dd[][] turnedNet = new Vector3Dd[4][4];
                for ( int i = 0; i < 16; ++i ) turnedNet[i/4][i%4] = turned(net[i/4][i%4], turns);
                final SubdividedBezierPatch turnedPatch =
                    new SubdividedBezierPatch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], ALL_STEPS[k], 0.001, turnedNet);
                for ( int s = 0; s < 49; ++s ) {
                    final Vector3Dd origin = new Vector3Dd(0.137 + 0.4*(s%7), 0.171 + 0.4*(s/7), 5);
                    final Vector3Dd direction = new Vector3Dd(0.05, -0.03, -1);
                    RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
                    RayHit turnedHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
                    final RayCrossingQuery query = new RayCrossingQuery(0, Double.POSITIVE_INFINITY);

                    // Action
                    final RayFirstHitStatus status =
                        patch.queryFirstHit(Ray.fromAffine(origin, direction), query, hit);
                    final RayFirstHitStatus turnedStatus = turnedPatch.queryFirstHit(
                        Ray.fromAffine(turned(origin, turns), turned(direction, turns)), query, turnedHit);

                    // Assert
                    assertThat(status).as(k + " " + s).isEqualTo(RayFirstHitStatus.Hit);
                    assertThat(turnedStatus).as(k + " " + turns + " " + s).isEqualTo(status);
                    expectNear(0, turned(hit.getPoint(), turns).subtract(turnedHit.getPoint()).length(), 1e-9);
                    // The interpolated normal of the smooth grid is not the same one in each axis
                    if ( ALL_SUBDIVISIONS[k] != BezierPatchSubdivision.SmoothGrid ) {
                        expectNear(0, turned(hit.getNormal(), turns).subtract(turnedHit.getNormal()).length(), 1e-6);
                    }
                    expectNear(1, turnedHit.getNormal().length(), 1e-6);
                }
            }
        }
    }

    /** Triangular patches: the four points of a side are the same one. */
    @Test
    void given_aPatchWithACollapsedSide_when_hit_then_theHitIsOnTheSurface()
    {
        for ( int side = 0; side < 4; ++side ) {
            // 1. Arrange
            // x = 3a and y = 3ab, with a and b the parameters u and v, or 1 - u...
            Vector3Dd[][] net = new Vector3Dd[4][4];
            for ( int i = 0; i < 4; ++i ) {
                for ( int j = 0; j < 4; ++j ) {
                    final int a = side == 0 ? i : side == 1 ? 3 - i : side == 2 ? j : 3 - j;
                    final int b = side < 2 ? j : i;
                    net[i][j] = new Vector3Dd(a, a*b/3.0, 0.2*a*Math.sin(0.9*b));
                }
            }
            for ( int k = 0; k < 5; ++k ) {
                final SubdividedBezierPatch patch =
                    new SubdividedBezierPatch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], ALL_STEPS[k], 0.001, net);
                for ( int s = 0; s < 9; ++s ) {
                    final double a = 0.22 + 0.3*(s%3);
                    final double b = 0.17 + 0.3*(s/3);
                    final double first = side % 2 == 0 ? a : 1 - a;
                    final Vector3Dd exact = side < 2 ? patch.evaluate(first, b) : patch.evaluate(b, first);
                    RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

                    // Action
                    final RayFirstHitStatus status = patch.queryFirstHit(
                        Ray.fromAffine(new Vector3Dd(exact.x(), exact.y(), 5), new Vector3Dd(0, 0, -1)),
                        new RayCrossingQuery(0, Double.POSITIVE_INFINITY), hit);

                    // Assert
                    assertThat(status).as(side + " " + k + " " + s).isEqualTo(RayFirstHitStatus.Hit);
                    expectNear(exact.z(), hit.getPoint().z(), 0.02, side + " " + k + " " + s);
                    expectNear(1, hit.getNormal().length(), 1e-9);
                }
            }
        }
    }

    @Test
    void given_aPatchOfASinglePoint_when_queried_then_thereIsNoHit()
    {
        // 1. Arrange
        Vector3Dd[][] net = new Vector3Dd[4][4];
        for ( int i = 0; i < 16; ++i ) net[i/4][i%4] = new Vector3Dd(1, 2, 3);

        for ( int k = 0; k < 5; ++k ) {
            final SubdividedBezierPatch patch = new SubdividedBezierPatch(ALL_SUBDIVISIONS[k], 2, 2, 0.001, net);

            // Action
            final RayFirstHitStatus status = patch.queryFirstHit(
                Ray.fromAffine(new Vector3Dd(1, 2, 5), new Vector3Dd(0, 0, -1)),
                new RayCrossingQuery(0, Double.POSITIVE_INFINITY), null);

            // Assert
            assertThat(status).as("" + k).isEqualTo(RayFirstHitStatus.Miss);
            expectNear(0, patch.evaluate(0.3, 0.6).subtract(new Vector3Dd(1, 2, 3)).length(), 1e-12);
        }
    }

    @Test
    void given_aBoundary_when_itsDetailIsAsked_then_itIsTheOneOfTheFirstHit()
    {
        // 1. Arrange
        Vector3Dd[][] net = new Vector3Dd[4][4];
        curvedNet(net);
        final Ray ray = Ray.fromAffine(new Vector3Dd(1.4, 1.1, 5), new Vector3Dd(0.1, 0, -2));
        final RayCrossingQuery query = new RayCrossingQuery(0, Double.POSITIVE_INFINITY);

        for ( int k = 0; k < 5; ++k ) {
            final SubdividedBezierPatch patch =
                new SubdividedBezierPatch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], ALL_STEPS[k], 0.001, net);
            final SubdividedBezierPatch other =
                new SubdividedBezierPatch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], ALL_STEPS[k], 0.001, net);
            RayHit first = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
            RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, true);
            RayHit reversedHit = new RayHit(RayHit.DETAIL_NORMAL, false);
            RayBoundary boundary = new RayBoundary();
            RayBoundary reversed = new RayBoundary();
            RayBoundary displaced = new RayBoundary();
            assertThat(patch.queryFirstHit(ray, query, first, boundary)).isEqualTo(RayFirstHitStatus.Hit);
            patch.queryFirstHit(ray, query, null, reversed);
            patch.queryFirstHit(ray, query, null, displaced);
            reversed.setNormalReversed(!boundary.isNormalReversed());
            displaced.setT(displaced.getT() + 0.5);

            // Action
            final RayFirstHitStatus status = patch.querySurfaceDetail(ray, boundary, hit);
            final RayFirstHitStatus reversedStatus = patch.querySurfaceDetail(ray, reversed, reversedHit);

            // Assert
            assertThat(status).as("" + k).isEqualTo(RayFirstHitStatus.Hit);
            assertThat(hit.getHitDistance()).isEqualTo(first.getHitDistance());
            expectNear(0, hit.getPoint().subtract(first.getPoint()).length(), 0);
            expectNear(0, hit.getNormal().subtract(first.getNormal()).length(), 0);
            assertThat(hit.getRay().getT()).isEqualTo(first.getHitDistance());
            assertThat(reversedStatus).isEqualTo(RayFirstHitStatus.Hit);
            expectNear(0, reversedHit.getNormal().add(hit.getNormal()).length(), 1e-12);
            assertThat(patch.querySurfaceDetail(ray, displaced, hit)).isEqualTo(RayFirstHitStatus.Indeterminate);
            assertThat(other.querySurfaceDetail(ray, boundary, hit)).isEqualTo(RayFirstHitStatus.InvalidInput);
            assertThat(patch.querySurfaceDetail(ray, boundary, null)).isEqualTo(RayFirstHitStatus.InvalidInput);
            assertThat(patch.querySurfaceDetail(
                Ray.fromAffine(new Vector3Dd(50, 1, 5), new Vector3Dd(0, 0, -1)), boundary, hit))
                .isEqualTo(RayFirstHitStatus.Indeterminate);
            assertThat(hit.hasHitDistance()).isFalse();
        }
    }

    /// Heights and normals that bezier.c of POV-Ray 1.0 (Bicubic_Patch, K&R C)
    /// computes for this net and these rays: the patch has to give the same bits
    @Test
    void given_aPatch_when_hit_then_theResultIsTheOneOfPovRay()
    {
        // 1. Arrange
        final double[][] heights = {{0, 0.5, -0.5, 0}, {0.5, -0.5, 0.5, 0}, {-0.5, 0.5, 1, -0.5}, {0, -0.5, 0, 0.5}};
        final double[] x = {1.25, 2.25};
        final double[] y = {1.25, 0.75};
        // By kind (grids, adaptive ones, smooth grid) and ray: z of the hit and its normal
        final double[][][] expected = {
            {{0.09876543209876498, 0.028108484905129717, -0.00891244643333379, 0.999565146138515},
             {0.05658436213991802, -0.10858084446000142, -0.1823085783525949, 0.9772276001400129}},
            {{0.1494140625, 0.04767039923172253, -0.13656925185304294, 0.9894828813503488},
             {-0.017578125, 0.2371667184761763, -0.1572789817263064, 0.9586528409984388}},
            {{0.09876543209876498, -0.3978939272363785, -0.913549293826952, 0.08430961046457812},
             {0.05658436213991802, 0.46756693874600924, 0.7245252771237407, 0.5064032786233245}}};
        final int[] kinds = {0, 0, 1, 1, 2};
        final Vector3Dd[][] net = new Vector3Dd[4][4];
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                net[i][j] = new Vector3Dd(i, j, heights[i][j]);
            }
        }

        for ( int k = 0; k < 5; k++ ) {
            final int steps = kinds[k] == 1 ? 2 : 3;
            final SubdividedBezierPatch patch =
                new SubdividedBezierPatch(ALL_SUBDIVISIONS[k], steps, steps, 0.0625, net);
            for ( int r = 0; r < 2; r++ ) {
                final double[] depths = new double[2];
                final Vector3Dd[] points = new Vector3Dd[2];
                final Vector3Dd[] normals = new Vector3Dd[2];

                // Action
                final int count = patch.intersect(new Vector3Dd(x[r], y[r], 4), new Vector3Dd(0, 0, -1),
                    SubdividedBezierPatch.POVRAY_MINIMUM_DEPTH, 0, 2, depths, points, normals);

                // Assert
                assertThat(count).as("kind %d, ray %d", k, r).isEqualTo(1);
                assertThat(new double[] {points[0].z(), normals[0].x(), normals[0].y(), normals[0].z()})
                    .as("kind %d, ray %d", k, r).containsExactly(expected[kinds[k]][r]);
            }
        }
    }
}
