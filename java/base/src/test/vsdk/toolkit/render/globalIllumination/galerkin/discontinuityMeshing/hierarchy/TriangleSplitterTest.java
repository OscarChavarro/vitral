package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PatchFrame;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The split of a triangle element: whatever the cut, the children cover the
parent and inherit its radiance and its discontinuity segments.
*/
class TriangleSplitterTest {
    private static final double TOLERANCE = 1.0e-9;

    private static DiscontinuitySegment segment(final PatchMesh mesh, double x0, double y0, double x1, double y1,
            DiscontinuitySegment.Type type, int level, int source) {
        return new DiscontinuitySegment(
            mesh.getFrame().toPlane(new Vector3Dd(x0, y0, 0)), mesh.getFrame().toPlane(new Vector3Dd(x1, y1, 0)),
            type, level, source, 0);
    }

    private static double childrenArea(final TriangleElement element) {
        double area = 0.0;
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            area += element.getChild(i).getArea();
        }
        return area;
    }

    /** Whether every child lies on one side of the vertical line x = x0 */
    private static boolean isCutAt(final TriangleElement element, double x0) {
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            boolean left = false;
            boolean right = false;
            for ( int k = 0; k < 3; k++ ) {
                left = left || element.getChild(i).getSpaceVertex(k).x() < x0 - TOLERANCE;
                right = right || element.getChild(i).getSpaceVertex(k).x() > x0 + TOLERANCE;
            }
            if ( left && right ) {
                return false;
            }
        }
        return true;
    }

    @Test
    void anElementWithoutSegmentsIsBisectedAtItsLongestEdge() {
        // Arrange: hypotenuse of length 5
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(3, 0, 0), new Vector3Dd(0, 4, 0), 0.5, 0);
        scene.buildMeshes();
        TriangleElement root = scene.getMeshes().get(0).getRoot(0);
        root.setRadiance(new ColorRgb(0.1, 0.2, 0.3));
        int[] nextId = {1};

        // Act
        TriangleSplitter.split(root, nextId, 0.0, TOLERANCE);

        // Assert
        expectEq(2, root.getNumberOfChildren());
        expectEq(3, nextId[0]);
        for ( int i = 0; i < 2; i++ ) {
            final TriangleElement child = root.getChild(i);
            expectEq(i + 1, child.getId());
            expectNear(3.0, child.getArea(), TOLERANCE);
            expectTrue(child.getParent() == root);
            expectTrue(child.getMesh() == root.getMesh());
            expectDoubleEq(0.3, child.getRadiance().getB());
        }
    }

    @Test
    void aSplitElementIsNotSplitAgain() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0), 0.5, 0);
        scene.buildMeshes();
        TriangleElement root = scene.getMeshes().get(0).getRoot(0);
        int[] nextId = {1};
        TriangleSplitter.split(root, nextId, 0.0, TOLERANCE);
        final TriangleElement child = root.getChild(0);

        // Act
        TriangleSplitter.split(root, nextId, 0.0, TOLERANCE);

        // Assert
        expectEq(3, nextId[0]);
        expectTrue(child == root.getChild(0));
    }

    @Test
    void aSegmentCutsTheElementAlongItsLineInThree() {
        // Arrange: the lines x = 1 of a triangle and of its clockwise mirror image,
        // near each of the ends so that both quadrilateral diagonals are used
        final double[] cuts = {0.5, 2.0};
        for ( int c = 0; c < 2; c++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(4, 0, 0), new Vector3Dd(0, 3, 0), 0.5, 0);
            scene.buildMeshes();
            final PatchMesh mesh = scene.getMeshes().get(0);
            TriangleElement root = mesh.getRoot(0);
            ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
            segments.add(segment(mesh, cuts[c], 0.1, cuts[c], 0.4, DiscontinuitySegment.Type.VE, 1, 0));
            root.setSegments(segments, TOLERANCE);
            int[] nextId = {1};

            // Act
            TriangleSplitter.split(root, nextId, 0.0, TOLERANCE);

            // Assert
            expectEq(3, root.getNumberOfChildren());
            expectNear(6.0, childrenArea(root), TOLERANCE);
            expectTrue(isCutAt(root, cuts[c]));
            for ( int i = 0; i < 3; i++ ) {
                expectEq(0, root.getChild(i).getNumberOfSegments());
            }
        }
    }

    @Test
    void aClockwiseElementIsCutToo() {
        // Arrange: an element given in the other order than the frame
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(4, 0, 0), new Vector3Dd(0, 3, 0), 0.5, 0);
        scene.buildMeshes();
        PatchMesh mesh = scene.getMeshes().get(0);
        final PatchFrame frame = mesh.getFrame();
        TriangleElement element = new TriangleElement(
            50, mesh, null, frame.toPlane(new Vector3Dd(0, 0, 0)), frame.toPlane(new Vector3Dd(0, 3, 0)),
            frame.toPlane(new Vector3Dd(4, 0, 0)));
        ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        segments.add(segment(mesh, 1, 0.1, 1, 0.4, DiscontinuitySegment.Type.EV, 1, 0));
        element.setSegments(segments, TOLERANCE);
        int[] nextId = {51};

        // Act
        TriangleSplitter.split(element, nextId, 0.0, TOLERANCE);

        // Assert
        expectEq(3, element.getNumberOfChildren());
        expectNear(6.0, childrenArea(element), TOLERANCE);
        expectTrue(isCutAt(element, 1.0));
    }

    @Test
    void aSegmentThroughAVertexCutsTheElementInTwo() {
        // Arrange: from the apex to the middle of the base
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(4, 0, 0), new Vector3Dd(1, 3, 0), 0.5, 0);
        scene.buildMeshes();
        final PatchMesh mesh = scene.getMeshes().get(0);
        TriangleElement root = mesh.getRoot(0);
        ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        segments.add(segment(mesh, 1, 3, 1, 0, DiscontinuitySegment.Type.D0, 1, 0));
        root.setSegments(segments, TOLERANCE);
        int[] nextId = {1};

        // Act
        TriangleSplitter.split(root, nextId, 0.0, TOLERANCE);

        // Assert: x = 1 cuts it 1 to 3
        expectEq(2, root.getNumberOfChildren());
        expectNear(6.0, childrenArea(root), TOLERANCE);
        expectNear(4.5, Math.max(root.getChild(0).getArea(), root.getChild(1).getArea()), TOLERANCE);
        expectTrue(isCutAt(root, 1.0));
    }

    @Test
    void contactLinesGoFirstThenTheLowestLevelThenTheMostEvenCut() {
        // Arrange: the candidate lines of a triangle, from the least to the most
        // preferred one, each at its own x
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(-2, 0, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 2, 0), 0.5, 0);
        scene.addTriangle(new Vector3Dd(-2, 0, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 2, 0), 0.5, 0);
        scene.addTriangle(new Vector3Dd(-2, 0, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 2, 0), 0.5, 0);
        scene.buildMeshes();
        ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        segments.add(segment(scene.getMeshes().get(0), -0.8, 0.1, -0.8, 0.5, DiscontinuitySegment.Type.VE, 1, 0));
        segments.add(segment(scene.getMeshes().get(0), -0.1, 0.1, -0.1, 0.5, DiscontinuitySegment.Type.VE, 2, 1));
        int[] nextId = {10};
        final double[] expected = {-0.8, 0.4, 0.9};

        // Act / Assert: the lowest level; the most even cut of that level; a contact line
        for ( int i = 0; i < 3; i++ ) {
            if ( i == 1 ) {
                segments.add(segment(scene.getMeshes().get(0), 0.4, 0.1, 0.4, 0.5, DiscontinuitySegment.Type.EV, 1, 2));
            }
            if ( i == 2 ) {
                segments.add(segment(scene.getMeshes().get(0), 0.9, 0.1, 0.9, 0.5, DiscontinuitySegment.Type.D0, 3, 3));
            }
            TriangleElement root = scene.getMeshes().get(i).getRoot(0);
            root.setSegments(segments, TOLERANCE);
            TriangleSplitter.split(root, nextId, 0.0, TOLERANCE);
            expectTrue(isCutAt(root, expected[i]));
            expectNear(4.0, childrenArea(root), TOLERANCE);
        }
    }

    @Test
    void aCutThatWouldLeaveATinyChildBecomesABisection() {
        // Arrange: a line that cuts off a corner of area 0.005
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(4, 0, 0), new Vector3Dd(0, 4, 0), 0.5, 0);
        scene.buildMeshes();
        final PatchMesh mesh = scene.getMeshes().get(0);
        TriangleElement root = mesh.getRoot(0);
        ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        segments.add(segment(mesh, 3.9, 0.01, 3.9, 0.05, DiscontinuitySegment.Type.VE, 1, 0));
        root.setSegments(segments, TOLERANCE);
        int[] nextId = {1};

        // Act
        TriangleSplitter.split(root, nextId, 0.1, TOLERANCE);

        // Assert: two equal halves, one of which keeps the segment
        expectEq(2, root.getNumberOfChildren());
        expectNear(4.0, root.getChild(0).getArea(), TOLERANCE);
        expectEq(1, root.getChild(0).getNumberOfSegments() + root.getChild(1).getNumberOfSegments());
    }
}
