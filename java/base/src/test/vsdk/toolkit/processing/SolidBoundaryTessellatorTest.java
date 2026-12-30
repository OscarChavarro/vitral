package vsdk.toolkit.processing;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.EnumSource;
import org.junit.jupiter.params.provider.NullSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.volume.BlobComponent;
import vsdk.toolkit.environment.geometry.volume.BlobSolid;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.csg.CsgBody;
import vsdk.toolkit.environment.scene.csg.CsgBodyEvaluator;
import vsdk.toolkit.environment.scene.csg.CsgOperation;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/processing/SolidBoundaryTessellatorTest.cpp`;
each test method has the name of its cpp test.
*/
class SolidBoundaryTessellatorTest
{
    // A placed sphere: a closed, outward mesh of genus 0 whose vertices lie on the
    // sphere, with the area and volume of the sphere within the resolution.
    @Test
    void SphereMeshIsClosedOutwardAndOnTheSurface()
    {
        // 1. Arrange
        SimpleBody ball = new SimpleBody();
        ball.setGeometry(new Sphere(1.0));
        ball.setPosition(new Vector3Dd(0.3, -0.2, 0.1));
        GeometryBounds region = new GeometryBounds();
        final boolean finiteSet =
            region.setFinite(new Vector3Dd(-0.8, -1.3, -1.0), new Vector3Dd(1.4, 0.9, 1.2));
        SolidBoundaryTessellationReport report = new SolidBoundaryTessellationReport();
        int onSurface = 0;

        // Action
        TriangleMesh mesh = SolidBoundaryTessellator.tessellate(ball, region, 32, report);

        // Assert
        final double[] normals = mesh.getVertexNormals();
        assertThat(finiteSet).isTrue();
        assertThat(mesh).isNotNull();
        expectTrue(TessellationMeshCheck.isClosedAndOriented(mesh));
        expectEq(2, TessellationMeshCheck.eulerCharacteristic(mesh));
        expectNear(4.0*Math.PI/3.0, TessellationMeshCheck.enclosedVolume(mesh), 0.03*4.0*Math.PI/3.0);
        expectNear(4.0*Math.PI, TessellationMeshCheck.area(mesh), 0.05*4.0*Math.PI);
        expectEq(0, report.getMidpointCrossings());
        expectEq(0, report.getRegionCrossings());
        expectEq(0, report.getPointClassifiedLines());
        expectEq(report.getTriangles(), mesh.getNumTriangles());
        expectEq(report.getBoundaryVertices() + report.getCellVertices(), mesh.getNumVertices());
        expectGt(report.getBoundaryVertices(), 0.95*mesh.getNumVertices());
        for (int v = 0; v < mesh.getNumVertices(); v++) {
            final Vector3Dd p = TessellationMeshCheck.vertex(mesh, v).subtract(ball.getPosition());
            expectNear(1.0, p.length(), report.getCellSize());
            if (Math.abs(p.length() - 1.0) < 1e-9) onSurface++;
            // Vertex normals are the sphere's outward normals.
            final Vector3Dd n = new Vector3Dd(normals[v*3], normals[v*3 + 1], normals[v*3 + 2]);
            expectGt(n.dotProduct(p.normalized()), 0.9);
        }
        expectEq(report.getBoundaryVertices(), onSurface);
    }

    // A CSG difference: the cavity is a second shell facing into it.
    @Test
    void CsgDifferenceKeepsTheCavity()
    {
        for (int e = 0; e < 2; e++) {
            // 1. Arrange
            CsgBody body = new CsgBody(CsgOperation.DIFFERENCE, e == 0 ? CsgBodyEvaluator.ROTH : CsgBodyEvaluator.CROSSING_MEMBERSHIP);
            SimpleBody outer = new SimpleBody();
            outer.setGeometry(new Box(2.0, 2.0, 2.0));
            SimpleBody hole = new SimpleBody();
            hole.setGeometry(new Sphere(0.6));
            final boolean outerLeafAdded = body.addLeaf(0, outer);
            final boolean holeLeafAdded = body.addLeaf(0, hole);
            GeometryBounds region = new GeometryBounds();
            final boolean finiteSet =
                region.setFinite(new Vector3Dd(-1.23, -1.23, -1.23), new Vector3Dd(1.23, 1.23, 1.23));
            SolidBoundaryTessellationReport report = new SolidBoundaryTessellationReport();
            final double expected = 8.0 - 4.0*Math.PI*0.216/3.0;

            // Action
            TriangleMesh mesh = SolidBoundaryTessellator.tessellate(body, region, 24, report);

            // Assert
            assertThat(outerLeafAdded).isTrue();
            assertThat(holeLeafAdded).isTrue();
            assertThat(finiteSet).isTrue();
            assertThat(mesh).isNotNull();
            expectTrue(TessellationMeshCheck.isClosedAndOriented(mesh), "" + e);
            // Two spheres' worth of Euler characteristic: the box shell and the cavity.
            expectEq(4, TessellationMeshCheck.eulerCharacteristic(mesh), "" + e);
            expectNear(expected, TessellationMeshCheck.enclosedVolume(mesh), 0.04*expected, "" + e);
            expectEq(0, report.getRegionCrossings(), "" + e);
            expectGt(report.getExactCrossings(), 0, "" + e);
        }
    }

    // A blob of two merged components is one closed shell.
    @Test
    void MergedBlobIsOneShell()
    {
        // 1. Arrange
        BlobSolid blob = new BlobSolid(0.6, false);
        blob.addComponent(new BlobComponent(new Vector3Dd(-0.8, 0, 0), 1.5, 1.0));
        blob.addComponent(new BlobComponent(new Vector3Dd(0.8, 0, 0), 1.5, 1.0));
        SimpleBody body = new SimpleBody();
        body.setGeometry(blob);
        GeometryBounds region = new GeometryBounds();

        // Action
        body.getSolidWorldBounds(region);

        // Assert
        assertThat(region.getKind()).isEqualTo(GeometryBounds.Kind.Finite);

        // Action
        SolidBoundaryTessellationReport report = new SolidBoundaryTessellationReport();
        TriangleMesh mesh = SolidBoundaryTessellator.tessellate(body, region.inflated(0.1), 40, report);

        // Assert
        assertThat(mesh).isNotNull();
        expectTrue(TessellationMeshCheck.isClosedAndOriented(mesh));
        expectEq(2, TessellationMeshCheck.eulerCharacteristic(mesh));
        expectGt(TessellationMeshCheck.enclosedVolume(mesh), 0);
        expectEq(0, report.getRegionCrossings());
        for (int v = 0; v < mesh.getNumVertices(); v++) {
            final Vector3Dd p = TessellationMeshCheck.vertex(mesh, v);
            // Every vertex is within a cell of the threshold surface.
            expectLt(Math.abs(blob.evaluateField(p)), 1.0, "" + v);
        }
    }

    // A solid larger than the region is closed by the region's sides.
    @Test
    void RegionClosesASolidThatLeavesIt()
    {
        // 1. Arrange
        SimpleBody ball = new SimpleBody();
        ball.setGeometry(new Sphere(3.0));
        GeometryBounds region = new GeometryBounds();
        boolean finiteSet = region.setFinite(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        SolidBoundaryTessellationReport report = new SolidBoundaryTessellationReport();

        // Action
        TriangleMesh mesh = SolidBoundaryTessellator.tessellate(ball, region, 8, report);

        // Assert
        assertThat(finiteSet).isTrue();
        assertThat(mesh).isNotNull();
        expectTrue(TessellationMeshCheck.isClosedAndOriented(mesh));
        expectNear(8.0, TessellationMeshCheck.enclosedVolume(mesh), 1e-9);
        expectGt(report.getRegionCrossings(), 0);
        expectEq(0, report.getExactCrossings());
    }

    @Test
    void InvalidRequestsAndEmptyResults()
    {
        // 1. Arrange
        SimpleBody ball = new SimpleBody();
        ball.setGeometry(new Sphere(1.0));
        SolidBoundaryTessellationReport report = new SolidBoundaryTessellationReport();
        GeometryBounds region = new GeometryBounds();

        // Action
        TriangleMesh firstMesh = SolidBoundaryTessellator.tessellate(ball, region, 8, report);

        // Assert
        assertThat(firstMesh).isNull();

        // Action
        region.setUnbounded();
        TriangleMesh secondMesh = SolidBoundaryTessellator.tessellate(ball, region, 8, report);
        boolean firstFiniteSet = region.setFinite(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        TriangleMesh thirdMesh = SolidBoundaryTessellator.tessellate(ball, region, 0, report);
        TriangleMesh fourthMesh = SolidBoundaryTessellator.tessellate(ball, region,
            SolidBoundaryTessellator.MAXIMUM_RESOLUTION + 1, report);
        boolean secondFiniteSet = region.setFinite(new Vector3Dd(5, 5, 5), new Vector3Dd(6, 6, 6));
        TriangleMesh mesh = SolidBoundaryTessellator.tessellate(ball, region, 8, report);

        // Assert
        assertThat(secondMesh).isNull();
        assertThat(firstFiniteSet).isTrue();
        assertThat(thirdMesh).isNull();
        assertThat(fourthMesh).isNull();
        // A region away from the solid gives an empty mesh.
        assertThat(secondFiniteSet).isTrue();
        assertThat(mesh).isNotNull();
        expectEq(0, mesh.getNumTriangles());
    }

    /** A ball that cannot classify a whole line, only points, or not even them. */
    private static final class PointwiseBall extends SimpleBody {
        private static final long serialVersionUID = 1L;
        private final GeometryContainment pointAnswer;

        PointwiseBall(GeometryContainment pointAnswer) {
            this.pointAnswer = pointAnswer;
            setGeometry(new Sphere(1.0));
        }

        @Override
        public RaySolidQueryStatus classifyRay(Ray ray, RayCrossingQuery query,
            RaySolidClassification classification) {
            return RaySolidQueryStatus.Unsupported;
        }

        @Override
        public GeometryContainment classifyPoint(Vector3Dd point, double tolerance) {
            return pointAnswer != null ? pointAnswer : super.classifyPoint(point, tolerance);
        }

        @Override
        public GeometryContainment classifyPointCertified(Vector3Dd point, double tolerance) {
            return pointAnswer == GeometryContainment.Indeterminate ?
                pointAnswer : super.classifyPointCertified(point, tolerance);
        }
    }

    private static GeometryBounds ballRegion()
    {
        GeometryBounds region = new GeometryBounds();
        region.setFinite(new Vector3Dd(-1.1, -1.1, -1.1), new Vector3Dd(1.1, 1.1, 1.1));
        return region;
    }

    @ParameterizedTest
    @NullSource
    @EnumSource(value = GeometryContainment.class, names = "Unsupported")
    void given_aBodyWithoutRayClassification_when_tessellated_then_itsPointsGiveTheSameMesh(
        GeometryContainment pointAnswer)
    {
        // 1. Arrange
        SimpleBody ball = new SimpleBody();
        ball.setGeometry(new Sphere(1.0));
        TriangleMesh expected = SolidBoundaryTessellator.tessellate(ball, ballRegion(), 16,
            new SolidBoundaryTessellationReport());
        SolidBoundaryTessellationReport report = new SolidBoundaryTessellationReport();

        // Action
        TriangleMesh mesh = SolidBoundaryTessellator.tessellate(
            new PointwiseBall(pointAnswer), ballRegion(), 16, report);

        // Assert
        assertThat(report.getPointClassifiedLines())
            .isEqualTo((report.getNodeCounts()[1] - 2)*(report.getNodeCounts()[2] - 2));
        assertThat(report.getUnknownNodes()).isZero();
        assertThat(mesh.getVertexPositions()).isEqualTo(expected.getVertexPositions());
        assertThat(mesh.getTriangleIndexes()).isEqualTo(expected.getTriangleIndexes());
    }

    @Test
    void given_aBodyOfUnknownContainment_when_tessellated_then_theNodesCountAsOutside()
    {
        // 1. Arrange
        SolidBoundaryTessellationReport report = new SolidBoundaryTessellationReport();

        // Action
        TriangleMesh mesh = SolidBoundaryTessellator.tessellate(
            new PointwiseBall(GeometryContainment.Indeterminate), ballRegion(), 8, report);

        // Assert
        assertThat(report.getUnknownNodes()).isEqualTo((report.getNodeCounts()[0] - 2)*
            (report.getNodeCounts()[1] - 2)*(report.getNodeCounts()[2] - 2));
        assertThat(mesh.getNumTriangles()).isZero();
    }
}
