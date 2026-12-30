package vsdk.toolkit.environment.geometry.curve;

import java.util.ArrayList;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologySummary;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class PolylineSetTest
{
    private static ArrayList<Integer> line(int[] indexes, int n)
    {
        ArrayList<Integer> result = new ArrayList<Integer>();
        for ( int i = 0; i < n; i++ ) {
            result.add(indexes[i]);
        }
        return result;
    }

    /**
    An open L along +X then +Y, a closed square at z = 5, and a single point
    */
    private static PolylineSet sample(double radius)
    {
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        points.add(new Vector3Dd(0, 0, 0));
        points.add(new Vector3Dd(2, 0, 0));
        points.add(new Vector3Dd(2, 2, 0));
        points.add(new Vector3Dd(0, 0, 5));
        points.add(new Vector3Dd(1, 0, 5));
        points.add(new Vector3Dd(1, 1, 5));
        points.add(new Vector3Dd(0, 1, 5));
        points.add(new Vector3Dd(9, 9, 9));
        int[] open = { 0, 1, 2 };
        int[] closed = { 3, 4, 5, 6, 3 };
        int[] single = { 7 };
        ArrayList<ArrayList<Integer> > polylines = new ArrayList<ArrayList<Integer> >();
        polylines.add(line(open, 3));
        polylines.add(line(closed, 5));
        polylines.add(line(single, 1));
        return new PolylineSet(points, polylines, new ArrayList<ColorRgb>(), true, radius);
    }

    private static final double TOLERANCE = 1.0e-9;

    @Test
    void RaysHitTheCapsulesAroundTheSegments()
    {
        // 1. Arrange
        PolylineSet lines = sample(0.1);
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayBoundary boundary = new RayBoundary();

        // Action
        // Down onto the middle of the first segment
        RayFirstHitStatus status = lines.queryFirstHit(Ray.fromAffine(new Vector3Dd(1, 0, 3), new Vector3Dd(0, 0, -1)),
            new RayCrossingQuery(0, 100), hit, boundary);

        // Assert
        assertThat(status).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(boundary.getT()).isCloseTo(2.9, within(TOLERANCE));
        assertThat(boundary.getSurfaceIndex()).isEqualTo(0);
        assertThat(lines).isEqualTo(boundary.getGeometry());
        assertThat(hit.getNormal().subtract(new Vector3Dd(0, 0, 1)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(2 + 4 + 1).isEqualTo(lines.getSegmentCount());

        // Past the end of a segment its half sphere is hit; beyond the radius, nothing
        RayHit end = new RayHit();
        assertThat(lines.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(2.05, -1, 0), new Vector3Dd(0, 1, 0)), end)).isTrue();
        assertThat(1 - Math.sqrt(0.01 - 0.0025)).isCloseTo(end.getHitDistance(), within(TOLERANCE));
        assertThat(lines.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(1, 0.2, 3), new Vector3Dd(0, 0, -1)), end)).isFalse();
        // The single point is a sphere, surface index 6
        assertThat(lines.queryFirstHit(Ray.fromAffine(new Vector3Dd(9, 9, 0), new Vector3Dd(0, 0, 1)),
            new RayCrossingQuery(0, 100), null, boundary)).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(boundary.getT()).isCloseTo(8.9, within(TOLERANCE));
        assertThat(boundary.getSurfaceIndex()).isEqualTo(6);
    }

    @Test
    void CrossingsAreTheBoundariesOfTheUnion()
    {
        // 1. Arrange
        PolylineSet lines = sample(0.1);
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        RayHit detail = new RayHit(RayHit.DETAIL_NORMAL, false);

        // Action
        // Along the first segment: inside the capsules of segments 0 and 1, joined
        RayCrossingSupport support = lines.emitRayCrossings(Ray.fromAffine(new Vector3Dd(-1, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 100), crossings);

        // Assert
        assertThat(support).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots.size()).isEqualTo(2);
        assertThat(crossings.roots.get(0)).isCloseTo(0.9, within(TOLERANCE));
        assertThat(crossings.roots.get(1)).isCloseTo(3.1, within(TOLERANCE));
        assertThat(crossings.surfaceIndices.get(0)).isEqualTo(0);
        assertThat(lines.querySurfaceDetail(Ray.fromAffine(new Vector3Dd(-1, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayBoundary(3.1, lines, false, crossings.surfaceIndices.get(1)), detail)).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(detail.getNormal().subtract(new Vector3Dd(1, 0, 0)).length()).isCloseTo(0.0, within(TOLERANCE));
    }

    @Test
    void BoundsIncludeThePickRadius()
    {
        // 1. Arrange
        PolylineSet lines = sample(0.5);
        GeometryBounds bounds = new GeometryBounds();

        // Action
        lines.getBounds(bounds);
        Calligraphic3DBuffer drawing = lines.exportToCalligraphic3DBuffer();

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        assertThat(bounds.getMinimum().subtract(new Vector3Dd(-0.5, -0.5, -0.5)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(bounds.getMaximum().subtract(new Vector3Dd(9.5, 9.5, 9.5)).length()).isCloseTo(0.0, within(TOLERANCE));
        // The single point is not drawn
        assertThat(drawing.getNumLines()).isEqualTo(6);
    }

    @Test
    void ExportsAWireWithAShellPerPolyline()
    {
        // 1. Arrange
        PolylineSet lines = sample(0.1);

        // Action
        PolyhedralBoundedSolid wire = lines.exportToPolyhedralBoundedSolid();

        // Assert
        assertThat(wire).isNotNull();
        // The topology is sound (Euler-Poincare per shell, edges with 2 halves).
        // A wire's faces go and come back along its edges: they have no area and
        // no plane, which validateIntermediate accepts only when asked to
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(wire, true)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(wire, false)).isFalse();
        PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary.from(wire);
        assertThat(summary.getInvalidEdgeAdjacencyCount()).isEqualTo(0);
        assertThat(2 * summary.getShellCount()).isEqualTo(summary.getVertexCount() - summary.getEdgeCount() + summary.getFaceCount());
        assertThat(summary.getShellCount()).isEqualTo(3);
        assertThat(3 + 4 + 1).isEqualTo(summary.getVertexCount());
        assertThat(2 + 4).isEqualTo(summary.getEdgeCount());
        // One face per shell, and the closed square splits its own in two
        assertThat(summary.getFaceCount()).isEqualTo(4);
    }

    @Test
    void RejectsWrongIndexesColorsAndRadius()
    {
        // 1. Arrange
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        points.add(new Vector3Dd(0, 0, 0));
        points.add(new Vector3Dd(1, 0, 0));
        int[] good = { 0, 1 };
        int[] wrong = { 0, 2 };
        ArrayList<ArrayList<Integer> > goodLines = new ArrayList<ArrayList<Integer> >();
        ArrayList<ArrayList<Integer> > wrongLines = new ArrayList<ArrayList<Integer> >();
        goodLines.add(line(good, 2));
        wrongLines.add(line(wrong, 2));
        ArrayList<ColorRgb> oneColor = new ArrayList<ColorRgb>();
        oneColor.add(new ColorRgb(1, 0, 0));

        // Action
        PolylineSet outOfRange = new PolylineSet(points, wrongLines, new ArrayList<ColorRgb>(), true, 0.1);
        PolylineSet colorPerPoint = new PolylineSet(points, goodLines, oneColor, true, 0.1);
        PolylineSet colorPerLine = new PolylineSet(points, goodLines, oneColor, false, 0.1);
        PolylineSet noRadius = new PolylineSet(points, goodLines, new ArrayList<ColorRgb>(), true, 0);
        GeometryBounds bounds = new GeometryBounds();
        outOfRange.getBounds(bounds);
        RayHit hit = new RayHit();

        // Assert
        assertThat(outOfRange.isValid()).isFalse();
        assertThat(colorPerPoint.isValid()).isFalse();
        assertThat(colorPerLine.isValid()).isTrue();
        assertThat(noRadius.isValid()).isFalse();
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);
        assertThat(outOfRange.exportToPolyhedralBoundedSolid()).isNull();
        assertThat(noRadius.queryFirstHit(Ray.fromAffine(new Vector3Dd(0.5, 0, 1), new Vector3Dd(0, 0, -1)),
            new RayCrossingQuery(0, 10), hit)).isEqualTo(RayFirstHitStatus.InvalidInput);
    }

    @Test
    void FacesWithAreaStillNeedAPlaneWhenFacesWithoutAreaAreAccepted()
    {
        // 1. Arrange: a box, and the same box with one corner moved off its faces
        Box box = new Box(new Vector3Dd(1, 1, 1));
        PolyhedralBoundedSolid solid = box.exportToPolyhedralBoundedSolid();
        PolyhedralBoundedSolid bent = box.exportToPolyhedralBoundedSolid();
        assertThat(solid).isNotNull();
        assertThat(bent).isNotNull();
        _PolyhedralBoundedSolidVertex corner = bent.getVerticesList().get(0);
        corner.setPosition(corner.getPosition().add(new Vector3Dd(0.25, 0.25, 0.25)));

        // Action and assert: the flag changes nothing for faces with area
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, true)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(bent, true)).isFalse();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(bent, false)).isFalse();
    }

    @Test
    void given_aHit_when_askingItsExtraInformation_then_itIsTheSame()
    {
        // 1. Arrange
        PolylineSet lines = sample(0.1);
        Ray ray = Ray.fromAffine(new Vector3Dd(1, 0.05, 3), new Vector3Dd(0, 0, -1));
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayHit extra = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayBoundary boundary = new RayBoundary();
        assertThat(lines.queryFirstHit(ray, new RayCrossingQuery(0, 100), hit, boundary))
            .isEqualTo(RayFirstHitStatus.Hit);

        // Action
        lines.doExtraInformation(ray, boundary.getT(), extra);

        // Assert
        assertThat(hit.getPoint().subtract(extra.getPoint()).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(hit.getNormal().subtract(extra.getNormal()).length()).isCloseTo(0.0, within(TOLERANCE));
        // On the cylinder of radius 0.1 around the x axis
        assertThat(new Vector3Dd(0, hit.getPoint().y(), hit.getPoint().z()).length()).isCloseTo(0.1, within(TOLERANCE));
    }

    @Test
    void given_polylines_when_copied_then_theCopyIsTheSameSet()
    {
        // 1. Arrange
        PolylineSet lines = sample(0.5);

        // Action
        PolylineSet copy = (PolylineSet)lines.copyGeometry();

        // Assert
        assertThat(copy).isNotSameAs(lines);
        assertThat(copy.isValid()).isTrue();
        assertThat(copy.getSegmentCount()).isEqualTo(lines.getSegmentCount());
        assertThat(copy.getMinMax()).containsExactly(
            new double[] {-0.5, -0.5, -0.5, 9.5, 9.5, 9.5}, within(TOLERANCE));
    }

    @Test
    void given_anEmptyLineOrAPointAtInfinity_when_created_then_itIsNotValid()
    {
        // 1. Arrange
        int[] indexes = {0, 1};
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        points.add(new Vector3Dd(0, 0, 0));
        points.add(new Vector3Dd(1, 0, 0));
        ArrayList<Vector3Dd> infinitePoints = new ArrayList<Vector3Dd>();
        infinitePoints.add(new Vector3Dd(0, 0, 0));
        infinitePoints.add(new Vector3Dd(Double.POSITIVE_INFINITY, 0, 0));
        ArrayList<ArrayList<Integer> > polylines = new ArrayList<ArrayList<Integer> >();
        polylines.add(line(indexes, 2));
        ArrayList<ArrayList<Integer> > withEmptyLine = new ArrayList<ArrayList<Integer> >();
        withEmptyLine.add(line(indexes, 2));
        withEmptyLine.add(line(indexes, 0));

        // Action
        PolylineSet valid = new PolylineSet(points, polylines, new ArrayList<ColorRgb>(), true, 0.1);
        PolylineSet emptyLine = new PolylineSet(points, withEmptyLine, new ArrayList<ColorRgb>(), true, 0.1);
        PolylineSet infinite = new PolylineSet(infinitePoints, polylines, new ArrayList<ColorRgb>(), true, 0.1);

        // Assert
        assertThat(valid.isValid()).isTrue();
        assertThat(emptyLine.isValid()).isFalse();
        assertThat(infinite.isValid()).isFalse();
    }
}
