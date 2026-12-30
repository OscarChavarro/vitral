package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologySummary;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Exercises the `Tube` (axis along Z, base at z = 0): ray intersection, ray
classification, point containment, and its boundary representation built
with Euler operators, also for the washer (height 0) case.
*/
class TubeTest
{
    private static final double TOLERANCE = 0.01;
    private static final double EPS = 1e-9;

    private static Ray ray(double ox, double oy, double oz,
                           double dx, double dy, double dz)
    {
        return new Ray(new Vector3Dd(ox, oy, oz), new Vector3Dd(dx, dy, dz));
    }

    private static RayHit fullHit()
    {
        return new RayHit(RayHit.DETAIL_ALL, true);
    }

    @Test
    void given_tube_when_rayFromOutsideHitsExternalWall_then_normalPointsOut()
    {
        // 1. Arrange
        Tube tube = new Tube(1, 2, 3);
        RayHit hit = fullHit();

        // Action
        boolean hitFound = tube.doIntersectionFirstHit(ray(-5, 0, 1, 1, 0, 0), hit);

        // Assert
        assertThat(hitFound).isTrue();
        assertThat(hit.getRay().getT()).isCloseTo(3, within(EPS));
        assertThat(hit.getNormal().x()).isCloseTo(-1, within(EPS));
    }

    @Test
    void given_tube_when_rayStartsInHole_then_hitsInternalWallWithNormalToAxis()
    {
        // 1. Arrange
        Tube tube = new Tube(1, 2, 3);
        RayHit hit = fullHit();

        // Action
        boolean hitFound = tube.doIntersectionFirstHit(ray(0, 0, 1, 1, 0, 0), hit);

        // Assert
        assertThat(hitFound).isTrue();
        assertThat(hit.getRay().getT()).isCloseTo(1, within(EPS));
        assertThat(hit.getNormal().x()).isCloseTo(-1, within(EPS));
    }

    @Test
    void given_tube_when_verticalRayOverWallOrHole_then_capOrNothingIsHit()
    {
        // 1. Arrange
        Tube tube = new Tube(1, 2, 3);
        RayHit hit = fullHit();

        // Action
        boolean firstHitFound = tube.doIntersectionFirstHit(ray(1.5, 0, 10, 0, 0, -1), hit);
        boolean secondHitFound = tube.doIntersectionFirstHit(ray(0.5, 0, 10, 0, 0, -1), fullHit());
        boolean thirdHitFound = tube.doIntersectionFirstHit(ray(2.5, 0, 10, 0, 0, -1), fullHit());

        // Assert
        assertThat(firstHitFound).isTrue();
        assertThat(hit.getRay().getT()).isCloseTo(7, within(EPS));
        assertThat(hit.getNormal().z()).isCloseTo(1, within(EPS));
        assertThat(secondHitFound).isFalse();
        assertThat(thirdHitFound).isFalse();
    }

    @Test
    void given_solidCylinderTube_when_rayCrossesAxis_then_oneInterval()
    {
        // 1. Arrange
        Tube tube = new Tube(0, 2, 3);
        RaySolidClassification c = new RaySolidClassification();

        // Action
        RaySolidQueryStatus status = tube.classifyRay(ray(-5, 0, 1, 1, 0, 0),
            new RayCrossingQuery(0, 100), c);

        // Assert
        assertThat(status).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(c.getBoundaries()).hasSize(2);
        assertThat(c.getBoundaries().get(0).getT()).isCloseTo(3, within(EPS));
        assertThat(c.getBoundaries().get(1).getT()).isCloseTo(7, within(EPS));
    }

    @Test
    void given_tube_when_rayCrossesHole_then_twoInteriorIntervals()
    {
        // 1. Arrange
        Tube tube = new Tube(1, 2, 3);
        RaySolidClassification c = new RaySolidClassification();
        double[] expected = {3, 4, 6, 7};

        // Action
        RaySolidQueryStatus status = tube.classifyRay(ray(-5, 0, 1, 1, 0, 0),
            new RayCrossingQuery(0, 100), c);

        // Assert
        assertThat(status).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(c.getInsideSegments().get(0)).isFalse();
        assertThat(c.getBoundaries()).hasSize(4);
        for ( int i = 0; i < 4; i++ ) {
            assertThat(c.getBoundaries().get(i).getT()).isCloseTo(expected[i], within(EPS));
            assertThat(c.getInsideSegments().get(i + 1)).isEqualTo(i % 2 == 0);
        }
    }

    @Test
    void given_tube_when_queryStartsInsideWall_then_startsInside()
    {
        // 1. Arrange
        Tube tube = new Tube(1, 2, 3);
        RaySolidClassification c = new RaySolidClassification();

        // Action
        tube.classifyRay(ray(-5, 0, 1, 1, 0, 0), new RayCrossingQuery(3.5, 100), c);

        // Assert
        assertThat(c.getInsideSegments().get(0)).isTrue();
        assertThat(c.getBoundaries()).hasSize(3);
        assertThat(c.getBoundaries().get(0).getT()).isCloseTo(4, within(EPS));
    }

    @Test
    void given_tube_when_pointsClassified_then_wallHoleAndCapsAreRespected()
    {
        // 1. Arrange
        Tube tube = new Tube(1, 2, 3);

        // Action
        int firstContainment = tube.doContainmentTest(new Vector3Dd(1.5, 0, 1), TOLERANCE);
        int secondContainment = tube.doContainmentTest(new Vector3Dd(0, 0.5, 1), TOLERANCE);
        int thirdContainment = tube.doContainmentTest(new Vector3Dd(0, 1.0, 1), TOLERANCE);
        int fourthContainment = tube.doContainmentTest(new Vector3Dd(2.0, 0, 1), TOLERANCE);
        int fifthContainment = tube.doContainmentTest(new Vector3Dd(1.5, 0, 3), TOLERANCE);
        int sixthContainment = tube.doContainmentTest(new Vector3Dd(2.5, 0, 1), TOLERANCE);
        int seventhContainment = tube.doContainmentTest(new Vector3Dd(1.5, 0, -0.5), TOLERANCE);

        // Assert
        assertThat(firstContainment).isEqualTo(Geometry.INSIDE);
        assertThat(secondContainment).isEqualTo(Geometry.OUTSIDE);
        assertThat(thirdContainment).isEqualTo(Geometry.LIMIT);
        assertThat(fourthContainment).isEqualTo(Geometry.LIMIT);
        assertThat(fifthContainment).isEqualTo(Geometry.LIMIT);
        assertThat(sixthContainment).isEqualTo(Geometry.OUTSIDE);
        assertThat(seventhContainment).isEqualTo(Geometry.OUTSIDE);
    }

    @Test
    void given_washer_when_raysAndPointsTested_then_onlyTheAnnulusIsHit()
    {
        // 1. Arrange
        Tube washer = new Tube(1, 2, 0);
        RayHit hit = fullHit();
        RaySolidClassification c = new RaySolidClassification();

        // Action
        boolean firstHitFound = washer.doIntersectionFirstHit(ray(1.5, 0, 5, 0, 0, -1), hit);

        // Assert
        assertThat(washer.isWasher()).isTrue();
        assertThat(firstHitFound).isTrue();
        assertThat(hit.getRay().getT()).isCloseTo(5, within(EPS));
        assertThat(hit.getNormal().z()).isCloseTo(1, within(EPS));

        // Action
        boolean secondHitFound = washer.doIntersectionFirstHit(ray(1.5, 0, -5, 0, 0, 1), hit);
        boolean thirdHitFound = washer.doIntersectionFirstHit(ray(0.5, 0, 5, 0, 0, -1), fullHit());
        int firstContainment = washer.doContainmentTest(new Vector3Dd(1.5, 0, 0), TOLERANCE);
        int secondContainment = washer.doContainmentTest(new Vector3Dd(0.5, 0, 0), TOLERANCE);
        washer.classifyRay(ray(1.5, 0, 5, 0, 0, -1), new RayCrossingQuery(0, 100), c);

        // Assert
        assertThat(secondHitFound).isTrue();
        assertThat(hit.getNormal().z()).isCloseTo(-1, within(EPS));
        assertThat(thirdHitFound).isFalse();
        assertThat(firstContainment).isEqualTo(Geometry.LIMIT);
        assertThat(secondContainment).isEqualTo(Geometry.OUTSIDE);
        assertThat(c.getBoundaries()).isEmpty();
    }

    private static void assertValidBrep(PolyhedralBoundedSolid solid,
        int expectedVertices, int expectedEdges, int expectedFaces)
    {
        PolyhedralBoundedSolidTopologySummary topology =
            PolyhedralBoundedSolidTopologySummary.from(solid);

        assertThat(topology.getVertexCount()).isEqualTo(expectedVertices);
        assertThat(topology.getEdgeCount()).isEqualTo(expectedEdges);
        assertThat(topology.getFaceCount()).isEqualTo(expectedFaces);
        assertThat(topology.getShellCount()).isEqualTo(1);
        StringBuilder msg = new StringBuilder();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid, msg))
            .as(msg.toString()).isTrue();
    }

    @Test
    void given_tube_when_exportedToBrep_then_isValidSolidOfGenusOne()
    {
        // 1. Arrange
        int n = 12;

        // Action
        PolyhedralBoundedSolid solid =
            new Tube(1, 2, 3).exportToPolyhedralBoundedSolid(n);

        // Assert
        // Top and bottom annuli (one face each, with a ring) plus n external
        // and n internal side faces; V - E + F - (L - F) = 2 (S - H) with
        // one ring in each cap and genus 1
        assertValidBrep(solid, 4 * n, 6 * n, 2 * n + 2);
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            Vector3Dd normal = face.getContainingPlane().getNormal();
            Vector3Dd p = face.getBoundariesList().get(0).getBoundaryStartHalfEdge()
                .getStartingVertex().getPosition();
            Vector3Dd centroid = faceCentroid(face);
            if ( Math.abs(normal.z()) > 0.5 ) {
                // Caps: outward along Z
                assertThat(Math.signum(normal.z()))
                    .isEqualTo(p.z() > 1.5 ? 1.0 : -1.0);
            }
            else {
                // Walls: away from the axis outside, towards it inside
                double radial = normal.x() * centroid.x() + normal.y() * centroid.y();
                double rho = Math.hypot(centroid.x(), centroid.y());
                assertThat(Math.signum(radial)).isEqualTo(rho > 1.5 ? 1.0 : -1.0);
            }
        }
    }

    @Test
    void given_washer_when_exportedToBrep_then_isLaminaWithHole()
    {
        // 1. Arrange
        int n = 12;

        // Action
        PolyhedralBoundedSolid solid =
            new Tube(1, 2, 0).exportToPolyhedralBoundedSolid(n);

        // Assert
        PolyhedralBoundedSolidTopologySummary topology =
            PolyhedralBoundedSolidTopologySummary.from(solid);

        assertThat(topology.getVertexCount()).isEqualTo(2 * n);
        assertThat(topology.getEdgeCount()).isEqualTo(2 * n);
        assertThat(topology.getFaceCount()).isEqualTo(2);
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            assertThat(solid.getPolygonsList().get(i).getBoundariesList().size())
                .isEqualTo(2);
        }
    }

    @Test
    void given_solidCylinderTube_when_exportedToBrep_then_isValid()
    {
        // 1. Arrange
        int n = 12;

        // Action
        PolyhedralBoundedSolid solid =
            new Tube(0, 2, 3).exportToPolyhedralBoundedSolid(n);

        // Assert
        assertValidBrep(solid, 2 * n, 3 * n, n + 2);
    }

    private static Vector3Dd faceCentroid(_PolyhedralBoundedSolidFace face)
    {
        var start = face.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        var he = start;
        Vector3Dd sum = new Vector3Dd(0, 0, 0);
        int count = 0;
        do {
            sum = sum.add(he.getStartingVertex().getPosition());
            count++;
            he = he.next();
        } while ( he != start );
        return sum.multiply(1.0 / count);
    }
}
