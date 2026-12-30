package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PatchFrame;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
A triangle of the element tree of a patch: its points, its segments and links.
*/
class TriangleElementTest {
    private static final double TOLERANCE = 1.0e-9;

    @Test
    void spacePointsAreAffineInTheParameters() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(1, 0, 2), new Vector3Dd(3, 0, 2), new Vector3Dd(1, 5, 2), 0.5, 0);
        scene.buildMeshes();
        final TriangleElement root = scene.getMeshes().get(0).getRoot(0);

        // Act
        final Vector3Dd p = root.spacePointAt(0.5, 0.2);
        final Vector3Dd centroid = root.getMesh().getFrame().toSpace(root.getPlaneCentroid());

        // Assert
        expectNear(0.0, p.distance(new Vector3Dd(2, 1, 2)), TOLERANCE);
        expectNear(0.0, centroid.distance(root.spacePointAt(1.0 / 3.0, 1.0 / 3.0)), TOLERANCE);
    }

    @Test
    void leafAtFindsTheLeafThatHoldsThePoint() {
        // Arrange: three levels of bisection
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0), 0.5, 0);
        scene.buildMeshes();
        TriangleElement root = scene.getMeshes().get(0).getRoot(0);
        final PatchFrame frame = root.getMesh().getFrame();
        int[] nextId = {1};
        TriangleSplitter.split(root, nextId, 0.0, TOLERANCE);
        TriangleSplitter.split(root.getChild(0), nextId, 0.0, TOLERANCE);
        TriangleSplitter.split(root.getChild(1), nextId, 0.0, TOLERANCE);

        // Act / Assert
        for ( int i = 1; i < 10; i++ ) {
            for ( int j = 1; i + j < 10; j++ ) {
                final Vector2Dd point = frame.toPlane(new Vector3Dd(0.1 * i, 0.1 * j, 0));
                final TriangleElement leaf = root.leafAt(point, TOLERANCE);
                expectTrue(leaf != null);
                expectTrue(leaf.isLeaf());
                expectTrue(leaf.contains(point, TOLERANCE));
                expectNear(0.125, leaf.getArea(), TOLERANCE);
            }
        }
        expectTrue(root.leafAt(frame.toPlane(new Vector3Dd(0.9, 0.9, 0)), TOLERANCE) == null);
    }

    @Test
    void setSegmentsClipsThemAndDropsTheOnesOutsideOrOnTheBoundary() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 2, 0), 0.5, 0);
        scene.buildMeshes();
        PatchMesh mesh = scene.getMeshes().get(0);
        final PatchFrame frame = mesh.getFrame();
        ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        // Through the triangle, on its base, outside, and only through its corner
        segments.add(new DiscontinuitySegment(
            frame.toPlane(new Vector3Dd(-1, 0.5, 0)), frame.toPlane(new Vector3Dd(3, 0.5, 0)), DiscontinuitySegment.Type.VE, 1, 3, 7));
        segments.add(new DiscontinuitySegment(
            frame.toPlane(new Vector3Dd(0.5, 0, 0)), frame.toPlane(new Vector3Dd(1, 0, 0)), DiscontinuitySegment.Type.VE, 1, 4, 0));
        segments.add(new DiscontinuitySegment(
            frame.toPlane(new Vector3Dd(5, 5, 0)), frame.toPlane(new Vector3Dd(6, 5, 0)), DiscontinuitySegment.Type.VE, 1, 5, 0));
        segments.add(new DiscontinuitySegment(
            frame.toPlane(new Vector3Dd(-1, 1, 0)), frame.toPlane(new Vector3Dd(1, -1, 0)), DiscontinuitySegment.Type.VE, 1, 6, 0));

        // Act
        mesh.getDiscontinuities().setSegments(segments);
        mesh.assignSegmentsToRoots();

        // Assert: only the first, between x = 0 and x = 1.5
        final TriangleElement root = mesh.getRoot(0);
        expectEq(1, root.getNumberOfSegments());
        final DiscontinuitySegment kept = root.getSegment(0);
        expectNear(0.0, frame.toSpace(kept.getStart()).distance(new Vector3Dd(0, 0.5, 0)), TOLERANCE);
        expectNear(0.0, frame.toSpace(kept.getEnd()).distance(new Vector3Dd(1.5, 0.5, 0)), TOLERANCE);
        expectEq(7, kept.getGenerator());
        expectTrue(root.hasSegmentsOf(3));
        expectFalse(root.hasSegmentsOf(4));
    }

    @Test
    void aContactLineIsRelevantForEverySource() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 2, 0), 0.5, 0);
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 2, 0), 0.5, 0);
        scene.buildMeshes();
        final PatchFrame frame = scene.getMeshes().get(0).getFrame();
        ArrayList<DiscontinuitySegment> event = new ArrayList<>();
        ArrayList<DiscontinuitySegment> contact = new ArrayList<>();
        event.add(new DiscontinuitySegment(
            frame.toPlane(new Vector3Dd(0.2, 0.5, 0)), frame.toPlane(new Vector3Dd(1, 0.5, 0)), DiscontinuitySegment.Type.EV, 1, 3, 0));
        contact.add(new DiscontinuitySegment(
            frame.toPlane(new Vector3Dd(0.2, 0.5, 0)), frame.toPlane(new Vector3Dd(1, 0.5, 0)), DiscontinuitySegment.Type.D0, 1, 3, 0));
        TriangleElement withEvent = scene.getMeshes().get(0).getRoot(0);
        TriangleElement withContact = scene.getMeshes().get(1).getRoot(0);

        // Act
        withEvent.setSegments(event, TOLERANCE);
        withContact.setSegments(contact, TOLERANCE);

        // Assert
        expectTrue(withEvent.hasRelevantSegments(3));
        expectFalse(withEvent.hasRelevantSegments(8));
        expectFalse(withEvent.hasRelevantSegments(-1));
        expectTrue(withContact.hasRelevantSegments(8));
        expectTrue(withContact.hasRelevantSegments(-1));
    }

    @Test
    void releaseLinksHandsThemOver() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.buildMeshes();
        TriangleElement root = scene.getMeshes().get(0).getRoot(0);
        TriangleElement other = scene.getMeshes().get(0).getRoot(1);
        TriangleLink link = new TriangleLink(root, other, 0.25, 0.1, 0.4, 0.5, ShadowRegions.Visibility.PARTIAL);
        root.addLink(link);
        root.setSplitRequested(true);
        ArrayList<TriangleLink> taken = new ArrayList<>();

        // Act
        expectEq(1, root.getNumberOfLinks());
        expectTrue(root.getLink(0) == link);
        root.releaseLinks(taken);

        // Assert
        expectEq(0, root.getNumberOfLinks());
        expectEq(1, taken.size());
        expectTrue(taken.get(0) == link);
        expectTrue(root.isSplitRequested());
        expectFalse(other.isSplitRequested());
    }
}
