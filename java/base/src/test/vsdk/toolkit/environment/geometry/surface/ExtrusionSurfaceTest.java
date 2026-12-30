package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologySummary;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class ExtrusionSurfaceTest
{
    private static ArrayList<Vector2Dd> section(double[][] xz, int n)
    {
        ArrayList<Vector2Dd> result = new ArrayList<Vector2Dd>();
        for ( int i = 0; i < n; i++ ) {
            result.add(new Vector2Dd(xz[i][0], xz[i][1]));
        }
        return result;
    }

    private static ArrayList<Vector3Dd> path(double[][] xyz, int n)
    {
        ArrayList<Vector3Dd> result = new ArrayList<Vector3Dd>();
        for ( int i = 0; i < n; i++ ) {
            result.add(new Vector3Dd(xyz[i][0], xyz[i][1], xyz[i][2]));
        }
        return result;
    }

    /**
    The VRML default: a unit square along +Y, capped
    */
    private static ExtrusionSurface defaultExtrusion(boolean caps)
    {
        return new ExtrusionSurface(section(SQUARE, 5), path(UP, 2), new ArrayList<Vector2Dd>(),
            new ArrayList<Vector3Dd>(), new ArrayList<Double>(), caps, caps, true, true, true, 0);
    }

    private static double firstHit(Geometry geometry, Ray ray, RayHit hit)
    {
        return geometry.doIntersectionFirstHit(ray, hit) ? hit.getHitDistance() : -1.0;
    }

    private static double brepVolume(PolyhedralBoundedSolid solid)
    {
        double sum = 0;
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            for ( int j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidHalfEdge first = face.getBoundariesList().get(j).getBoundaryStartHalfEdge();
                _PolyhedralBoundedSolidHalfEdge he = first;
                do {
                    Vector3Dd a = he.getStartingVertex().getPosition();
                    Vector3Dd b = he.next().getStartingVertex().getPosition();
                    sum += first.getStartingVertex().getPosition().dotProduct(a.crossProduct(b)) / 6.0;
                    he = he.next();
                } while ( he != first );
            }
        }
        return sum;
    }

    private static final double TOLERANCE = 1.0e-9;

    private static final double[][] SQUARE = { {1, 1}, {1, -1}, {-1, -1}, {-1, 1}, {1, 1} };

    private static final double[][] UP = { {0, 0, 0}, {0, 1, 0} };

    @Test
    void TheDefaultIsACappedBoxLookingOut()
    {
        // 1. Arrange
        ExtrusionSurface box = defaultExtrusion(true);
        RayHit side = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        RayHit top = new RayHit(RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        RayHit bottom = new RayHit(RayHit.DETAIL_NORMAL, false);

        // Action
        double sideT = firstHit(box, Ray.fromAffine(new Vector3Dd(5, 0.25, 0.5), new Vector3Dd(-1, 0, 0)), side);
        double topT = firstHit(box, Ray.fromAffine(new Vector3Dd(0.5, 5, 0), new Vector3Dd(0, -1, 0)), top);
        double bottomT = firstHit(box, Ray.fromAffine(new Vector3Dd(0, -5, 0), new Vector3Dd(0, 1, 0)), bottom);
        PolyhedralBoundedSolid solid = box.exportToPolyhedralBoundedSolid();

        // Assert
        assertThat(sideT).isCloseTo(4.0, within(TOLERANCE));
        assertThat(side.getNormal().subtract(new Vector3Dd(1, 0, 0)).length()).isCloseTo(0.0, within(TOLERANCE));
        // A quarter of the edge from (1, 1) to (1, -1), which is a quarter of the square's length
        assertThat(0.25 / 4).isCloseTo(side.getU(), within(TOLERANCE));
        assertThat(side.getV()).isCloseTo(0.25, within(TOLERANCE));
        assertThat(topT).isCloseTo(4.0, within(TOLERANCE));
        assertThat(top.getNormal().subtract(new Vector3Dd(0, 1, 0)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(top.getU()).isCloseTo(0.75, within(TOLERANCE));
        assertThat(top.getV()).isCloseTo(0.5, within(TOLERANCE));
        assertThat(bottomT).isCloseTo(5.0, within(TOLERANCE));
        assertThat(bottom.getNormal().subtract(new Vector3Dd(0, -1, 0)).length()).isCloseTo(0.0, within(TOLERANCE));
        // 8 side triangles and 2 caps
        assertThat(box.getPolygonCount()).isEqualTo(10);
        assertThat(solid).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).isTrue();
        assertThat(brepVolume(solid)).isCloseTo(4.0, within(TOLERANCE));
    }

    @Test
    void ScaleOrientationAndAStraightSpineAlongX()
    {
        // 1. Arrange
        // A quarter turn about the spine's Y at the second point, and scale 2
        double[][] alongX = { {0, 0, 0}, {3, 0, 0} };
        ArrayList<Vector2Dd> scales = new ArrayList<Vector2Dd>();
        scales.add(new Vector2Dd(1, 1));
        scales.add(new Vector2Dd(2, 2));
        ArrayList<Vector3Dd> axes = new ArrayList<Vector3Dd>();
        ArrayList<Double> angles = new ArrayList<Double>();
        axes.add(new Vector3Dd(0, 1, 0));
        angles.add(0.0);
        ExtrusionSurface surface = new ExtrusionSurface(section(SQUARE, 5), path(alongX, 2), scales, axes, angles, false, true, true, true, true, 0);
        RayHit end = new RayHit(RayHit.DETAIL_NORMAL, false);

        // Action
        // The end cap is at x = 3, a square of half side 2, looking along +X
        double endT = firstHit(surface, Ray.fromAffine(new Vector3Dd(8, 1.9, 0), new Vector3Dd(-1, 0, 0)), end);
        RayHit miss = new RayHit();
        double outsideT = firstHit(surface, Ray.fromAffine(new Vector3Dd(8, 2.1, 0), new Vector3Dd(-1, 0, 0)), miss);

        // Assert
        assertThat(endT).isCloseTo(5.0, within(TOLERANCE));
        assertThat(end.getNormal().subtract(new Vector3Dd(1, 0, 0)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(outsideT).isEqualTo(-1.0);
    }

    @Test
    void OrientationTwistsTheCrossSection()
    {
        // 1. Arrange
        // An eighth of a turn at the top: the square's corner (1, 1) goes to x = sqrt(2)
        double[][] twoPoints = { {0, 0, 0}, {0, 2, 0} };
        ArrayList<Vector3Dd> axes = new ArrayList<Vector3Dd>();
        ArrayList<Double> angles = new ArrayList<Double>();
        axes.add(new Vector3Dd(0, 1, 0));
        axes.add(new Vector3Dd(0, 1, 0));
        angles.add(0.0);
        angles.add(Math.PI / 4);
        ExtrusionSurface twisted = new ExtrusionSurface(section(SQUARE, 5), path(twoPoints, 2), new ArrayList<Vector2Dd>(), axes, angles, false, true, true, true, true, 0);
        RayHit hit = new RayHit();

        // Action
        double t = firstHit(twisted, Ray.fromAffine(new Vector3Dd(5, 2.5, 0), new Vector3Dd(0, -1, 0)), hit);
        double past = firstHit(twisted, Ray.fromAffine(new Vector3Dd(1.4, 2.5, 0), new Vector3Dd(0, -1, 0)), hit);

        // Assert
        assertThat(t).isEqualTo(-1.0);
        assertThat(past).isCloseTo(0.5, within(TOLERANCE));
    }

    @Test
    void AClosedRingExportsASolidUsableInCsg()
    {
        // 1. Arrange
        double[][] diamond = { {0.3, 0}, {0, -0.3}, {-0.3, 0}, {0, 0.3}, {0.3, 0} };
        double[][] octagon = new double[9][3];
        for ( int i = 0; i < 9; i++ ) {
            octagon[i][0] = 2 * Math.cos(i * Math.PI / 4);
            octagon[i][1] = 0;
            octagon[i][2] = 2 * Math.sin(i * Math.PI / 4);
        }
        octagon[8][0] = octagon[0][0];
        octagon[8][2] = octagon[0][2];
        ExtrusionSurface ring = new ExtrusionSurface(section(diamond, 5), path(octagon, 9), new ArrayList<Vector2Dd>(), new ArrayList<Vector3Dd>(), new ArrayList<Double>(), false, false, true, true, true, 0);
        // Pappus (the area of the diamond times the length of the octagon), but
        // each cross section is in the plane bisecting a corner, not stretched:
        // across each segment it is narrower by cos(pi / 8) in the plane of the ring
        double volume = 0.18 * 8 * 4 * Math.sin(Math.PI / 8) * Math.cos(Math.PI / 8);

        // Action
        PolyhedralBoundedSolid solid = ring.exportToPolyhedralBoundedSolid();

        // Assert
        assertThat(solid).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).isTrue();
        PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary.from(solid);
        assertThat(summary.getShellCount()).isEqualTo(1);
        // 8 x 4 quadrilaterals as triangles, on 8 x 4 vertices (a torus)
        assertThat(summary.getFaceCount()).isEqualTo(64);
        assertThat(summary.getVertexCount()).isEqualTo(32);
        assertThat(volume).isCloseTo(brepVolume(solid), within(1e-9));

        // Action
        // Half of the ring is cut away by a box over x > 0
        Box half = new Box(new Vector3Dd(0, -1, -3), new Vector3Dd(3, 1, 3));
        PolyhedralBoundedSolid cutter = half.exportToPolyhedralBoundedSolid();
        PolyhedralBoundedSolid difference = PolyhedralBoundedSolidModeler.setOp(solid, cutter,
            PolyhedralBoundedSolidModeler.SUBTRACT, false, true, false);

        // Assert
        assertThat(difference).isNotNull();
        assertThat(volume / 2).isCloseTo(brepVolume(difference), within(1e-6));
    }

    @Test
    void CapsOfAClosedSpineCancelOutInTheBrep()
    {
        // 1. Arrange
        // As NIST's PROTO tests: a ring with the default caps, both on the joint
        double[][] diamond = { {0.3, 0}, {0, -0.3}, {-0.3, 0}, {0, 0.3}, {0.3, 0} };
        double[][] square = { {2, 0, 0}, {0, 0, 2}, {-2, 0, 0}, {0, 0, -2}, {2, 0, 0} };
        ExtrusionSurface ring = new ExtrusionSurface(section(diamond, 5), path(square, 5), new ArrayList<Vector2Dd>(), new ArrayList<Vector3Dd>(), new ArrayList<Double>(), true, true, true, true, true, 0);
        RayHit hit = new RayHit();

        // Action
        PolyhedralBoundedSolid solid = ring.exportToPolyhedralBoundedSolid();

        // Assert
        // The surface keeps its caps: 4 x 4 quadrilaterals as triangles, and 2 caps
        assertThat(ring.getPolygonCount()).isEqualTo(34);
        assertThat(solid).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).isTrue();
        assertThat(solid.getPolygonsList().size()).isEqualTo(32);
        assertThat(brepVolume(solid)).isGreaterThan(0);
    }

    @Test
    void AnOpenTubeExportsALamina()
    {
        // 1. Arrange
        ExtrusionSurface tube = defaultExtrusion(false);

        // Action
        PolyhedralBoundedSolid solid = tube.exportToPolyhedralBoundedSolid();

        // Assert
        assertThat(solid).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).isTrue();
        assertThat(solid.getPolygonsList().size()).isEqualTo(16);
        assertThat(brepVolume(solid)).isCloseTo(0.0, within(TOLERANCE));
    }
}
