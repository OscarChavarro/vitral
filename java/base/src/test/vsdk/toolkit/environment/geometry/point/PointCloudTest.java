package vsdk.toolkit.environment.geometry.point;

import java.util.ArrayList;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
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

class PointCloudTest
{
    private static ArrayList<Vector3Dd> threePoints()
    {
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        points.add(new Vector3Dd(0, 0, 0));
        points.add(new Vector3Dd(0, 0, 0.15));
        points.add(new Vector3Dd(4, 0, 0));
        return points;
    }

    private static final double TOLERANCE = 1.0e-9;

    @Test
    void RaysHitTheSpheresAroundThePoints()
    {
        // 1. Arrange
        PointCloud cloud = new PointCloud(threePoints(), new ArrayList<ColorRgb>(), 0.1);
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayBoundary boundary = new RayBoundary();
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();

        // Action
        RayFirstHitStatus status = cloud.queryFirstHit(Ray.fromAffine(new Vector3Dd(4, 0, -3), new Vector3Dd(0, 0, 1)),
            new RayCrossingQuery(0, 100), hit, boundary);
        // Through the first two points, whose spheres overlap
        cloud.emitRayCrossings(Ray.fromAffine(new Vector3Dd(0, 0, -1), new Vector3Dd(0, 0, 1)), new RayCrossingQuery(0, 100), crossings);

        // Assert
        assertThat(status).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(boundary.t).isCloseTo(2.9, within(TOLERANCE));
        assertThat(boundary.surfaceIndex).isEqualTo(2);
        assertThat(hit.normal.subtract(new Vector3Dd(0, 0, -1)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(crossings.roots.size()).isEqualTo(2);
        assertThat(crossings.roots.get(0)).isCloseTo(0.9, within(TOLERANCE));
        assertThat(crossings.roots.get(1)).isCloseTo(1.25, within(TOLERANCE));
        assertThat(crossings.surfaceIndices.get(0)).isEqualTo(0);
        assertThat(crossings.surfaceIndices.get(1)).isEqualTo(1);
        RayHit miss = new RayHit();
        assertThat(cloud.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(2, 0, -1), new Vector3Dd(0, 0, 1)), miss)).isFalse();
    }

    @Test
    void BoundsAndBrepOfIsolatedVertices()
    {
        // 1. Arrange
        ArrayList<ColorRgb> colors = new ArrayList<ColorRgb>();
        colors.add(new ColorRgb(1, 0, 0));
        PointCloud cloud = new PointCloud(threePoints(), new ArrayList<ColorRgb>(), 0.5);
        PointCloud wrongColors = new PointCloud(threePoints(), colors, 0.5);
        GeometryBounds bounds = new GeometryBounds();
        GeometryBounds wrongBounds = new GeometryBounds();

        // Action
        cloud.getBounds(bounds);
        wrongColors.getBounds(wrongBounds);
        PolyhedralBoundedSolid solid = cloud.exportToPolyhedralBoundedSolid();

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        assertThat(bounds.getMinimum().subtract(new Vector3Dd(-0.5, -0.5, -0.5)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(bounds.getMaximum().subtract(new Vector3Dd(4.5, 0.5, 0.65)).length()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(solid).isNotNull();
        // One vertex, one face and no edge per shell: faces without area (see
        // PolylineSetTest)
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, true)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).isFalse();
        PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary.from(solid);
        assertThat(summary.getFaceCount()).isEqualTo(3);
        assertThat(summary.getShellCount()).isEqualTo(3);
        assertThat(summary.getVertexCount()).isEqualTo(3);
        assertThat(summary.getEdgeCount()).isEqualTo(0);
        assertThat(wrongColors.isValid()).isFalse();
        assertThat(wrongBounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);
    }
}
