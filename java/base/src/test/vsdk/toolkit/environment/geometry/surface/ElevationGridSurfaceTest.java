package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologySummary;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class ElevationGridSurfaceTest
{
    private static ArrayList<Double> values(double[] v, int n)
    {
        ArrayList<Double> result = new ArrayList<Double>();
        for ( int i = 0; i < n; i++ ) {
            result.add(v[i]);
        }
        return result;
    }

    private static Ray downAt(double x, double z)
    {
        return Ray.fromAffine(new Vector3Dd(x, 10, z), new Vector3Dd(0, -1, 0));
    }

    private static final double TOLERANCE = 1.0e-9;

    private static final double[] PLANE = { 0, 1, 2, 1, 2, 3, 2, 3, 4 };

    private static final double[] BUMP = { 0, 0, 0, 0, 1, 0, 0, 0, 0 };

    @Test
    void HitsTheTrianglesOfEachCell()
    {
        // 1. Arrange
        ElevationGridSurface plane = new ElevationGridSurface(3, 3, 1, 1, values(PLANE, 9));
        ElevationGridSurface bump = new ElevationGridSurface(3, 3, 1, 1, values(BUMP, 9));
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        RayBoundary boundary = new RayBoundary();

        // Action
        RayFirstHitStatus status = plane.queryFirstHit(downAt(1.25, 0.5), new RayCrossingQuery(0, 100), hit, boundary);

        // Assert
        assertThat(status).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(10 - 1.75).isCloseTo(boundary.t, within(TOLERANCE));
        assertThat(plane).isEqualTo(boundary.geometry);
        // Cell (1, 0), its first triangle (below the diagonal from (2, 0) to (1, 1))
        assertThat(boundary.surfaceIndex).isEqualTo(2);
        assertThat(hit.normal.subtract(new Vector3Dd(-1, 1, -1).normalized()).length()).isCloseTo(0.0, within(TOLERANCE));
        // Default texture coordinates: s along +X, t along +Z, 0 to 1
        assertThat(hit.u).isCloseTo(0.625, within(TOLERANCE));
        assertThat(hit.v).isCloseTo(0.25, within(TOLERANCE));
        assertThat(plane.getPolygonCount()).isEqualTo(8);

        // The bump: on cell (0, 0) the second triangle holds the middle point
        RayHit high = new RayHit();
        bump.doIntersectionFirstHit(downAt(0.75, 0.75), high);
        RayHit low = new RayHit();
        bump.doIntersectionFirstHit(downAt(0.25, 0.25), low);
        assertThat(high.getHitDistance()).isCloseTo(10 - 0.5, within(TOLERANCE));
        assertThat(low.getHitDistance()).isCloseTo(10.0, within(TOLERANCE));
    }

    @Test
    void CcwAndNormalsPerCellOrientTheFront()
    {
        // 1. Arrange
        ArrayList<Vector3Dd> cellNormals = new ArrayList<Vector3Dd>();
        for ( int i = 0; i < 4; i++ ) {
            cellNormals.add(new Vector3Dd(i, 1, 0));
        }
        ElevationGridSurface clockwise = new ElevationGridSurface(3, 3, 1, 1, values(BUMP, 9), new ArrayList<Vector3Dd>(), true, new ArrayList<ColorRgb>(), true, new ArrayList<Vector2Dd>(), false, true, 0);
        ElevationGridSurface perCell = new ElevationGridSurface(3, 3, 1, 1, values(BUMP, 9), cellNormals, false, new ArrayList<ColorRgb>(), true, new ArrayList<Vector2Dd>(), true, true, 0);
        RayHit a = new RayHit(RayHit.DETAIL_NORMAL, false);
        RayHit b = new RayHit(RayHit.DETAIL_NORMAL, false);
        RayBoundary boundary = new RayBoundary();

        // Action
        clockwise.queryFirstHit(downAt(1.9, 1.9), new RayCrossingQuery(0, 100), a);
        perCell.queryFirstHit(downAt(1.9, 0.1), new RayCrossingQuery(0, 100), b, boundary);
        RayHit detail = new RayHit(RayHit.DETAIL_NORMAL, false);
        RayFirstHitStatus status = perCell.querySurfaceDetail(downAt(1.9, 0.1), boundary, detail);

        // Assert
        assertThat(a.normal.y()).isLessThan(0);
        assertThat(b.normal.subtract(new Vector3Dd(1, 1, 0).normalized()).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(status).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(detail.normal.subtract(new Vector3Dd(1, 1, 0).normalized()).length()).isCloseTo(0.0, within(TOLERANCE));
    }

    @Test
    void CrossingsAndBoundsAreThoseOfTheSurface()
    {
        // 1. Arrange
        ElevationGridSurface plane = new ElevationGridSurface(3, 3, 1, 1, values(PLANE, 9));
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        GeometryBounds bounds = new GeometryBounds();

        // Action
        plane.emitRayCrossings(downAt(0.5, 0.25), new RayCrossingQuery(0, 100), crossings);
        plane.getBounds(bounds);

        // Assert
        assertThat(crossings.roots.size()).isEqualTo(1);
        assertThat(plane).isEqualTo(crossings.geometries.get(0));
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        assertThat(bounds.getMinimum().subtract(new Vector3Dd(0, 0, 0)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(bounds.getMaximum().subtract(new Vector3Dd(2, 4, 2)).length()).isCloseTo(0.0, within(TOLERANCE));
    }

    @Test
    void ExportsALaminaAndRejectsWrongSizes()
    {
        // 1. Arrange
        ElevationGridSurface bump = new ElevationGridSurface(3, 3, 1, 1, values(BUMP, 9));
        ElevationGridSurface wrong = new ElevationGridSurface(3, 2, 1, 1, values(BUMP, 9));
        GeometryBounds bounds = new GeometryBounds();

        // Action
        PolyhedralBoundedSolid solid = bump.exportToPolyhedralBoundedSolid();
        wrong.getBounds(bounds);

        // Assert
        assertThat(solid).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).isTrue();
        assertThat(PolyhedralBoundedSolidTopologySummary.from(solid).getFaceCount()).isEqualTo(16);
        assertThat(PolyhedralBoundedSolidTopologySummary.from(solid).getShellCount()).isEqualTo(1);
        assertThat(bump.isValid()).isTrue();
        assertThat(wrong.isValid()).isFalse();
        assertThat(wrong.getPolygonCount()).isEqualTo(0);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);
    }
}
