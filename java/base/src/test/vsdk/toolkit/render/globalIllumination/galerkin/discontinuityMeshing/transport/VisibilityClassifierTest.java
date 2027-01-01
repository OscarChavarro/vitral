package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.planarPolygonClipper.PlanarPolygonClipper;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;

import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
When the shadow regions decide the visibility of a link, and when the
shadow rays must.
*/
class VisibilityClassifierTest {
    private static Polygon2D squareOn(final PatchMesh mesh, double x0, double y0, double x1, double y1) {
        Polygon2D result = new Polygon2D();
        ArrayList<Vector2Dd> corners = new ArrayList<>();
        corners.add(mesh.getFrame().toPlane(new Vector3Dd(x0, y0, 0)));
        corners.add(mesh.getFrame().toPlane(new Vector3Dd(x1, y0, 0)));
        corners.add(mesh.getFrame().toPlane(new Vector3Dd(x1, y1, 0)));
        corners.add(mesh.getFrame().toPlane(new Vector3Dd(x0, y1, 0)));
        PlanarPolygonClipper.setPolygon(corners, result);
        return result;
    }

    @Test
    void theRegionsDecideOnlyForSourcesOfLevelOne() {
        // Arrange: a triangle whose centroid, (1, 1), lies in an umbra
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(3, 0, 0), new Vector3Dd(0, 3, 0), 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, 1);
        scene.buildMeshes();
        PatchMesh receiverMesh = scene.getMeshes().get(0);
        PatchMesh sourceMesh = scene.getMeshes().get(1);
        TriangleElement receiver = receiverMesh.getRoot(0);
        final TriangleElement source = sourceMesh.getRoot(0);
        final Vector2Dd centre = receiver.getPlaneCentroid();
        final VisibilityClassifier rays = new VisibilityClassifier(false);
        final VisibilityClassifier regions = new VisibilityClassifier(true);

        // Act / Assert: without regions, without polygon, of another level
        expectTrue(rays.classify(receiver, source) == ShadowRegions.Visibility.PARTIAL);
        expectTrue(regions.classify(receiver, source) == ShadowRegions.Visibility.PARTIAL);
        expectTrue(
            VisibilityClassifier.classifyPoint(receiverMesh, sourceMesh, centre) == ShadowRegions.Visibility.PARTIAL);
        sourceMesh.setSourcePolygonIndex(0);
        sourceMesh.setSourceLevel(2);
        expectTrue(regions.classify(receiver, source) == ShadowRegions.Visibility.PARTIAL);

        // Level 1 and no occluders
        sourceMesh.setSourceLevel(1);
        expectTrue(regions.classify(receiver, source) == ShadowRegions.Visibility.VISIBLE);
        expectTrue(
            VisibilityClassifier.classifyPoint(receiverMesh, sourceMesh, centre) == ShadowRegions.Visibility.VISIBLE);

        // In the umbra
        receiverMesh.getDiscontinuities().setRegions(
            0, new ShadowRegions(squareOn(receiverMesh, 0.5, 0.5, 1.5, 1.5), squareOn(receiverMesh, 0, 0, 2, 2)));
        expectTrue(regions.classify(receiver, source) == ShadowRegions.Visibility.OCCLUDED);
        expectTrue(
            VisibilityClassifier.classifyPoint(receiverMesh, sourceMesh, centre) == ShadowRegions.Visibility.OCCLUDED);

        // With a segment of the source inside, some of the element may see it
        ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        segments.add(new DiscontinuitySegment(
            receiverMesh.getFrame().toPlane(new Vector3Dd(0.5, 0.5, 0)), receiverMesh.getFrame().toPlane(new Vector3Dd(1.5, 0.5, 0)),
            DiscontinuitySegment.Type.VE, 1, 0, 0));
        receiver.setSegments(segments, 1.0e-9);
        expectTrue(regions.classify(receiver, source) == ShadowRegions.Visibility.PARTIAL);
    }
}
