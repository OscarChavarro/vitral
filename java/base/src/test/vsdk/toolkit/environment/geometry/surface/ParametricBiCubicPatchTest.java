package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the evaluation of bicubic patches. `Vector3Dd` is immutable, so the
point must be the returned value of `evaluate` (the former form, which wrote
it into a given vector, returned always the origin).
 */
class ParametricBiCubicPatchTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_planarBilinearBezierMesh_when_evaluated_then_matchesTheTypeScriptPort()
    {
        // 1. Arrange
        Vector3Dd[][] points = new Vector3Dd[4][4];
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                points[i][j] = new Vector3Dd(i / 3.0, j / 3.0, 0);
            }
        }
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        patch.buildBezierPatch(points);

        // Action
        Vector3Dd position = patch.evaluate(0.5, 0.5);
        Vector3Dd tangent = patch.evaluateTangent(0.5, 0.5);
        Vector3Dd binormal = patch.evaluateBinormal(0.5, 0.5);
        Vector3Dd normal = patch.evaluateNormal(0.5, 0.5);

        // Assert
        assertThat(position.x()).isCloseTo(0.5, offset(EPS));
        assertThat(position.y()).isCloseTo(0.5, offset(EPS));
        assertThat(position.z()).isCloseTo(0.0, offset(EPS));
        assertThat(tangent.x()).isCloseTo(1.0, offset(EPS));
        assertThat(binormal.y()).isCloseTo(1.0, offset(EPS));
        assertThat(normal.z()).isCloseTo(1.0, offset(EPS));
    }

    @Test
    @SuppressWarnings("deprecation")
    void given_fergusonPatch_when_evaluatedAtItsCorners_then_givesTheContourPoints()
    {
        // 1. Arrange
        // The patch created by the scene editor
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        patch.buildFergusonPatch(buildEditorContour());

        // Action
        Vector3Dd p00 = patch.evaluate(0, 0);
        Vector3Dd p10 = patch.evaluate(1, 0);
        Vector3Dd p11 = patch.evaluate(1, 1);
        Vector3Dd p01 = patch.evaluate(0, 1);
        Vector3Dd legacy = patch.evaluate(new Vector3Dd(), 1, 1);

        // Assert
        assertThat(p00.subtract(new Vector3Dd(0, 0, 0)).length()).isLessThan(EPS);
        assertThat(p10.subtract(new Vector3Dd(1, 0, 0)).length()).isLessThan(EPS);
        assertThat(p11.subtract(new Vector3Dd(1, 1, 0.4)).length()).isLessThan(EPS);
        assertThat(p01.subtract(new Vector3Dd(0, 1, 0)).length()).isLessThan(EPS);
        assertThat(legacy).isEqualTo(p11);
    }

    @Test
    void given_curvedPatch_when_derivativesAreEvaluated_then_matchFiniteDifferences()
    {
        // 1. Arrange
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        patch.buildFergusonPatch(buildEditorContour());
        double h = 1.0e-6;

        for ( double s = 0.1; s < 1; s += 0.2 ) {
            for ( double t = 0.1; t < 1; t += 0.2 ) {
                // Action
                Vector3Dd tangent = patch.evaluateTangent(s, t);
                Vector3Dd binormal = patch.evaluateBinormal(s, t);
                Vector3Dd normal = patch.evaluateNormal(s, t);

                // Assert
                Vector3Dd ds = patch.evaluate(s + h, t).subtract(patch.evaluate(s - h, t))
                    .multiply(0.5/h);
                Vector3Dd dt = patch.evaluate(s, t + h).subtract(patch.evaluate(s, t - h))
                    .multiply(0.5/h);
                assertThat(tangent.subtract(ds.normalized()).length()).isLessThan(1.0e-6);
                assertThat(binormal.subtract(dt.normalized()).length()).isLessThan(1.0e-6);
                assertThat(normal.subtract(ds.crossProduct(dt).normalized()).length())
                    .isLessThan(1.0e-6);
            }
        }
    }

    @Test
    void given_aPatch_when_exportedToQuadMesh_then_itsVerticesAreOnThePatch()
    {
        // 1. Arrange
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        patch.buildFergusonPatch(buildEditorContour());
        patch.setApproximationSteps(4);

        // Action
        QuadMesh mesh = patch.exportToQuadMesh();

        // Assert
        double[] positions = mesh.getVertexPositions();
        assertThat(positions).hasSize(3*25);
        assertThat(mesh.getNumQuads()).isEqualTo(16);
        for ( int i = 0; i <= 4; i++ ) {
            for ( int j = 0; j <= 4; j++ ) {
                int k = 3*(5*i + j);
                Vector3Dd vertex =
                    new Vector3Dd(positions[k], positions[k+1], positions[k+2]);
                assertThat(vertex.subtract(patch.evaluate(i/4.0, j/4.0)).length())
                    .isLessThan(EPS);
            }
        }
    }

    @Test
    void given_aPatchNotBuilt_when_queried_then_hasNoHitsNorControlPoints()
    {
        // 1. Arrange
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        Ray ray = new Ray(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, -1));

        // Action
        Ray hit = patch.doIntersectionFirstHit(ray);
        boolean isHit = patch.doIntersectionFirstHit(ray, new RayHit());

        // Assert
        assertThat(hit).isNull();
        assertThat(isHit).isFalse();
        assertThat(patch.getBezierControlPoint(0, 0)).isNull();
    }

    @Test
    void given_planarBezierPatch_when_rayHitsItsInterior_then_reportsExactHitData()
    {
        // 1. Arrange
        ParametricBiCubicPatch patch = buildPlanarBezierPatch();
        Ray ray = new Ray(new Vector3Dd(0.3, 0.6, 5), new Vector3Dd(0, 0, -1));
        RayHit hit = new RayHit();

        // Action
        boolean intersects = patch.doIntersectionFirstHit(ray, hit);

        // Assert
        assertThat(intersects).isTrue();
        assertThat(hit.getHitDistance()).isCloseTo(5.0, offset(EPS));
        assertThat(hit.getPoint().subtract(new Vector3Dd(0.3, 0.6, 0)).length()).isLessThan(EPS);
        assertThat(hit.getNormal().z()).isCloseTo(1.0, offset(EPS));
        assertThat(hit.getU()).isCloseTo(0.3, offset(EPS));
        assertThat(hit.getV()).isCloseTo(0.6, offset(EPS));
        assertThat(hit.getTangent().x()).isCloseTo(1.0, offset(EPS));
    }

    @Test
    void given_planarBezierPatch_when_rayMissesOrPointsAway_then_reportsNoHit()
    {
        // 1. Arrange
        ParametricBiCubicPatch patch = buildPlanarBezierPatch();
        Ray outside = new Ray(new Vector3Dd(1.5, 0.5, 5), new Vector3Dd(0, 0, -1));
        Ray away = new Ray(new Vector3Dd(0.5, 0.5, 5), new Vector3Dd(0, 0, 1));
        Ray parallel = new Ray(new Vector3Dd(-1, 0.5, 1), new Vector3Dd(1, 0, 0));

        // Action
        boolean outsideHitFound = patch.doIntersectionFirstHit(outside, new RayHit());
        boolean awayHitFound = patch.doIntersectionFirstHit(away, new RayHit());
        boolean parallelHitFound = patch.doIntersectionFirstHit(parallel, new RayHit());
        Ray legacyHit = patch.doIntersectionFirstHit(outside);

        // Assert
        assertThat(outsideHitFound).isFalse();
        assertThat(awayHitFound).isFalse();
        assertThat(parallelHitFound).isFalse();
        assertThat(legacyHit).isNull();
    }

    @Test
    void given_bezierPatch_when_askedForBezierNet_then_returnsItsControlPoints()
    {
        // 1. Arrange
        Vector3Dd[][] points = buildDomeNet();
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();

        // Action
        patch.buildBezierPatch(points);

        // Assert
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                assertThat(patch.getBezierControlPoint(i, j)
                    .subtract(points[i][j]).length()).isLessThan(EPS);
            }
        }
    }

    @Test
    void given_curvedPatches_when_raysAimAtSurfacePoints_then_hitsLieOnTheSurface()
    {
        // 1. Arrange
        ParametricBiCubicPatch dome = new ParametricBiCubicPatch();
        dome.buildBezierPatch(buildDomeNet());
        ParametricBiCubicPatch ferguson = new ParametricBiCubicPatch();
        ferguson.buildFergusonPatch(buildEditorContour());
        ParametricBiCubicPatch[] patches = { dome, ferguson };
        Vector3Dd[] eyes = {
            new Vector3Dd(0.3, -0.2, 4), new Vector3Dd(-3, 2, 1.5),
            new Vector3Dd(2, 3, -2)
        };

        for ( ParametricBiCubicPatch patch : patches ) {
            for ( Vector3Dd eye : eyes ) {
                for ( int a = 1; a < 10; a++ ) {
                    for ( int b = 1; b < 10; b++ ) {
                        Vector3Dd target = patch.evaluate(a / 10.0, b / 10.0);
                        Vector3Dd direction = target.subtract(eye).normalized();
                        double targetDistance = target.subtract(eye).length();
                        RayHit hit = new RayHit();

                        // Action
                        boolean intersects = patch.doIntersectionFirstHit(
                            new Ray(eye, direction), hit);

                        // Assert
                        // The nearest hit is on the surface, not
                        // beyond the aimed point, and its (u, v) are coherent
                        assertThat(intersects).isTrue();
                        assertThat(hit.getHitDistance())
                            .isLessThanOrEqualTo(targetDistance + 1.0e-6);
                        Vector3Dd onSurface = patch.evaluate(hit.getU(), hit.getV());
                        assertThat(onSurface.subtract(hit.getPoint()).length())
                            .isLessThan(1.0e-6);
                        assertThat(hit.getNormal().dotProduct(direction))
                            .isLessThanOrEqualTo(0.0);
                    }
                }
            }
        }
    }

    @Test
    void given_planarAndCurvedPatches_when_rayLeavesFromTheSurface_then_doesNotHitItself()
    {
        // 1. Arrange
        // Shadow rays as built by LightingShader, with an origin
        // offset of VSDK.EPSILON along the light direction
        ParametricBiCubicPatch dome = new ParametricBiCubicPatch();
        dome.buildBezierPatch(buildDomeNet());
        Vector3Dd lightDirection = new Vector3Dd(-0.1, 0.05, 1).normalized();

        for ( int a = 0; a <= 20; a++ ) {
            for ( int b = 0; b <= 20; b++ ) {
                Vector3Dd p = dome.evaluate(a / 20.0, b / 20.0);
                Vector3Dd origin = p.add(lightDirection.multiply(1.0e-6));
                RayHit hit = new RayHit(RayHit.DETAIL_NONE, false);

                // Action
                boolean intersects = dome.doIntersectionFirstHit(
                    new Ray(origin, lightDirection), hit);

                // Assert
                assertThat(intersects)
                    .as("self hit from (%d, %d) at distance %s", a, b,
                        hit.getHitDistance())
                    .isFalse();
            }
        }
    }

    @Test
    void given_fergusonPatch_when_minMaxRequested_then_containsSampledSurface()
    {
        // 1. Arrange
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        patch.buildFergusonPatch(buildEditorContour());

        // Action
        double[] minMax = patch.getMinMax();

        // Assert
        for ( int a = 0; a <= 20; a++ ) {
            for ( int b = 0; b <= 20; b++ ) {
                Vector3Dd p = patch.evaluate(a / 20.0, b / 20.0);
                assertThat(p.x()).isBetween(minMax[0] - EPS, minMax[3] + EPS);
                assertThat(p.y()).isBetween(minMax[1] - EPS, minMax[4] + EPS);
                assertThat(p.z()).isBetween(minMax[2] - EPS, minMax[5] + EPS);
            }
        }
    }

    private static ParametricBiCubicPatch buildPlanarBezierPatch()
    {
        Vector3Dd[][] points = new Vector3Dd[4][4];
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                points[i][j] = new Vector3Dd(i / 3.0, j / 3.0, 0);
            }
        }
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        patch.buildBezierPatch(points);
        return patch;
    }

    private static Vector3Dd[][] buildDomeNet()
    {
        Vector3Dd[][] points = new Vector3Dd[4][4];
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                boolean inner = (i == 1 || i == 2) && (j == 1 || j == 2);
                points[i][j] = new Vector3Dd(
                    i / 3.0 + 0.1 * Math.sin(j), j / 3.0, inner ? 1.2 : 0.2 * i);
            }
        }
        return points;
    }

    private static ParametricCurve buildEditorContour()
    {
        ParametricCurve contour = new ParametricCurve();

        contour.addPoint(new Vector3Dd[] {
            new Vector3Dd(0, 0, 0), new Vector3Dd(0, -1, 0), new Vector3Dd(1, 0, 0)
        }, ParametricCurve.HERMITE);
        contour.addPoint(new Vector3Dd[] {
            new Vector3Dd(1, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0)
        }, ParametricCurve.HERMITE);
        contour.addPoint(new Vector3Dd[] {
            new Vector3Dd(1, 1, 0.4), new Vector3Dd(0, 1, 0), new Vector3Dd(-1, 0, 0)
        }, ParametricCurve.HERMITE);
        contour.addPoint(new Vector3Dd[] {
            new Vector3Dd(0, 1, 0), new Vector3Dd(-1, 0, 0), new Vector3Dd(0, -1, 0)
        }, ParametricCurve.HERMITE);
        contour.addPoint(contour.getPoint(0), ParametricCurve.HERMITE);
        return contour;
    }

    @Test
    void given_aRay_when_onlyTheDetailIsAsked_then_itIsTheOneOfTheHit()
    {
        // 1. Arrange
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        Vector3Dd[][] points = new Vector3Dd[4][4];
        for ( int i = 0; i < 16; i++ ) {
            points[i / 4][i % 4] = new Vector3Dd(i / 4 / 3.0, i % 4 / 3.0, 0);
        }
        patch.buildBezierPatch(points);
        Ray ray = new Ray(new Vector3Dd(0.3, 0.6, 2), new Vector3Dd(0, 0, -1));
        Ray missing = new Ray(new Vector3Dd(3, 0.6, 2), new Vector3Dd(0, 0, -1));
        RayHit detail = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayHit missingDetail = new RayHit(RayHit.DETAIL_POINT, false);
        RayHit distance = new RayHit(RayHit.DETAIL_NONE, false);

        // Action
        patch.doExtraInformation(ray, 2, detail);
        patch.doExtraInformation(missing, 2, missingDetail);
        boolean isHit = patch.doIntersectionFirstHit(ray, distance);
        Ray hit = patch.doIntersectionFirstHit(ray);
        Ray noHit = patch.doIntersectionFirstHit(missing);

        // Assert
        assertThat(detail.getPoint().subtract(new Vector3Dd(0.3, 0.6, 0)).length()).isLessThan(1e-6);
        assertThat(Math.abs(detail.getNormal().z())).isCloseTo(1, org.assertj.core.api.Assertions.within(1e-6));
        // Without a hit, the point of the ray
        assertThat(missingDetail.getPoint().subtract(new Vector3Dd(3, 0.6, 0)).length()).isLessThan(EPS);
        assertThat(isHit).isTrue();
        assertThat(distance.getHitDistance()).isCloseTo(2, org.assertj.core.api.Assertions.within(1e-6));
        assertThat(hit.getT()).isCloseTo(2, org.assertj.core.api.Assertions.within(1e-6));
        assertThat(noHit).isNull();
    }
}
