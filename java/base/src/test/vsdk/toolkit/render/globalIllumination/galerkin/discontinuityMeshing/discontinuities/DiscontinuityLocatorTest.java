package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.planarPolygonClipper.PlanarPolygonClipper;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.SourcePolygon;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.SourcePolygonBuilder;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The location of the shadow regions and of the discontinuity segments on a
floor, on scenes whose umbra and penumbra are known by similar triangles.
*/
class DiscontinuityLocatorTest {
    /** Makes the source polygons of the emitters and locates the discontinuities of the mesh 0 */
    private static int locate(GalerkinTestScene scene, boolean withEvents) {
        scene.buildMeshes();
        for ( int i = 0; i < scene.getMeshes().size(); i++ ) {
            if ( scene.getFaces().isLightSource(i) ) {
                scene.getMeshes().get(i).setSourceLevel(1);
            }
        }
        ArrayList<SourcePolygon> sources = new ArrayList<>();
        SourcePolygonBuilder.build(scene.getMeshes(), 1, sources);
        final OccluderIndex index = new OccluderIndex(scene.getMeshes());
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        DiscontinuityLocator.locate(
            scene.getMeshes().get(0), scene.getMeshes(), sources, index, withEvents, scratch.getClipper());
        final int numberOfSources = sources.size();
        return numberOfSources;
    }

    /** The class of a point of the plane z = 0 in the regions of the source 0 on the mesh 0 */
    private static ShadowRegions.Visibility classify(GalerkinTestScene scene, double x, double y) {
        final PatchMesh mesh = scene.getMeshes().get(0);
        return mesh.getDiscontinuities().getRegions(0).classify(
            mesh.getFrame().toPlane(new Vector3Dd(x, y, 0)), 1.0e-6);
    }

    /** The end of a segment of the mesh 0, in space */
    private static Vector3Dd endOf(GalerkinTestScene scene, int segment, boolean last) {
        final PatchMesh mesh = scene.getMeshes().get(0);
        final DiscontinuitySegment s = mesh.getDiscontinuities().getSegment(segment);
        return mesh.getFrame().toSpace(last ? s.getEnd() : s.getStart());
    }

    @Test
    void theShadowOfASquareUnderASquareLight() {
        // Arrange: from a point L of the light at z = 2, a point O at z = 1 falls on 2 O - L:
        // the penumbra is [-1, 2] x [-1, 2] and the umbra [0, 1] x [0, 1]
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(-2, -2, 0, 5, 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, 1);
        scene.addFloor(0, 0, 1, 1, 0.5, 0);

        // Act
        final int numberOfSources = locate(scene, true);

        // Assert
        expectEq(1, numberOfSources);
        for ( int i = 0; i < 10; i++ ) {
            for ( int j = 0; j < 10; j++ ) {
                final double x = -1.75 + 0.5 * i;
                final double y = -1.75 + 0.5 * j;
                final boolean umbra = x > 0 && x < 1 && y > 0 && y < 1;
                final boolean penumbra = x > -1 && x < 2 && y > -1 && y < 2;
                final ShadowRegions.Visibility found = classify(scene, x, y);
                expectTrue(found == (umbra ? ShadowRegions.Visibility.OCCLUDED
                    : (penumbra ? ShadowRegions.Visibility.PARTIAL : ShadowRegions.Visibility.VISIBLE)));
            }
        }
    }

    @Test
    void theEventsOfASquareUnderASquareLight() {
        // Arrange: every edge of the shadows of the four source vertices and of the four
        // occluder vertices lies on a line x or y = -1, 0, 1 or 2
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(-2, -2, 0, 5, 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, 1);
        scene.addFloor(0, 0, 1, 1, 0.5, 0);

        // Act
        locate(scene, true);

        // Assert: one merged segment over each line
        final DiscontinuityTable table = scene.getMeshes().get(0).getDiscontinuities();
        expectEq(8, table.getNumberOfSegments());
        expectEq(0, table.getUnclassifiedPairs());
        for ( int i = 0; i < table.getNumberOfSegments(); i++ ) {
            final Vector3Dd a = endOf(scene, i, false);
            final Vector3Dd b = endOf(scene, i, true);
            expectNear(3.0, a.distance(b), 1.0e-5);
            final double fixed = Math.abs(a.x() - b.x()) < 1.0e-5 ? a.x() : a.y();
            expectNear(Math.floor(fixed + 0.5), fixed, 1.0e-5);
            expectFalse(table.getSegment(i).getType() == DiscontinuitySegment.Type.D0);
            expectEq(0, table.getSegment(i).getSource());
            expectEq(1, table.getSegment(i).getLevel());
            if ( i > 0 ) {
                expectTrue(table.getSegment(i - 1).compareTo(table.getSegment(i)) < 0);
            }
        }
    }

    @Test
    void aSmallOccluderHasNoUmbra() {
        // Arrange: an occluder of half the side of the light, halfway: the umbra is a point
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(-2, -2, 0, 5, 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, 1);
        scene.addFloor(0.3, 0.3, 1, 0.4, 0.5, 0);

        // Act
        locate(scene, true);

        // Assert: the penumbra is [-0.4, 1.4]
        expectTrue(classify(scene, 0.5, 0.5) == ShadowRegions.Visibility.PARTIAL);
        expectTrue(classify(scene, 1.35, 1.35) == ShadowRegions.Visibility.PARTIAL);
        expectTrue(classify(scene, 1.45, 0.5) == ShadowRegions.Visibility.VISIBLE);
        expectFalse(PlanarPolygonClipper.hasArea(scene.getMeshes().get(0).getDiscontinuities().getRegions(0).getUmbra()));
    }

    @Test
    void twoOccludersMakeOneRegion() {
        // Arrange: two halves of the unit square, not in the order of space
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(-2, -2, 0, 5, 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, 1);
        scene.addRectangle(new Vector3Dd(0.5, 0, 1), new Vector3Dd(0.5, 0, 0), new Vector3Dd(0, 1, 0), 0.5, 0);
        scene.addRectangle(new Vector3Dd(0, 0, 1), new Vector3Dd(0.5, 0, 0), new Vector3Dd(0, 1, 0), 0.5, 0);

        // Act
        locate(scene, true);

        // Assert: as one square
        expectTrue(classify(scene, 0.5, 0.5) == ShadowRegions.Visibility.OCCLUDED);
        expectTrue(classify(scene, 0.1, 0.9) == ShadowRegions.Visibility.OCCLUDED);
        expectTrue(classify(scene, 1.5, 0.5) == ShadowRegions.Visibility.PARTIAL);
        expectTrue(classify(scene, -1.5, 0.5) == ShadowRegions.Visibility.VISIBLE);
    }

    @Test
    void patchesThatCastNoShadowOnTheReceiverAreNoOccluders() {
        // Arrange: beside the shaft, over the light, under the floor, in the plane of the light,
        // and between but looking down (its back is transparent)
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, 1);
        scene.addFloor(1.5, 1.5, 1, 1, 0.5, 0);
        scene.addFloor(0, 0, 3, 1, 0.5, 0);
        scene.addFloor(0, 0, -1, 1, 0.5, 0);
        scene.addCeiling(1, 0, 2, 1, 0.5, 0);
        scene.addCeiling(0, 0, 1, 1, 0.5, 0);

        // Act
        locate(scene, true);

        // Assert
        final DiscontinuityTable table = scene.getMeshes().get(0).getDiscontinuities();
        expectTrue(table.getRegions(0) == null);
        expectEq(0, table.getNumberOfSegments());
    }

    @Test
    void aSourceThatDoesNotFaceTheReceiverHasNoRegions() {
        // Arrange: a light that looks up, and one under the floor
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addFloor(0, 0, 2, 1, 0, 1);
        scene.addFloor(0, 0, -2, 1, 0, 1);
        scene.addFloor(0, 0, 1, 1, 0.5, 0);

        // Act
        final int numberOfSources = locate(scene, true);

        // Assert
        expectEq(2, numberOfSources);
        expectTrue(scene.getMeshes().get(0).getDiscontinuities().getRegions(0) == null);
        expectTrue(scene.getMeshes().get(0).getDiscontinuities().getRegions(1) == null);
    }

    @Test
    void aLightDoesNotShadowItself() {
        // Arrange: the receiver is the light
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 1);
        scene.addFloor(0.2, 0.2, 1, 0.5, 0.5, 0);

        // Act
        locate(scene, true);

        // Assert
        expectTrue(scene.getMeshes().get(0).getDiscontinuities().getRegions(0) == null);
    }

    @Test
    void tooManyOccludersLeaveThePairToTheShadowRays() {
        // Arrange: 144 squares between the light and the floor
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 2, 1, 0, 1);
        for ( int i = 0; i < 144; i++ ) {
            scene.addFloor((i % 12) / 12.0, (i / 12) / 12.0, 1, 0.05, 0.5, 0);
        }

        // Act
        locate(scene, true);

        // Assert
        final DiscontinuityTable table = scene.getMeshes().get(0).getDiscontinuities();
        expectEq(1, table.getUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.TOO_MANY_OCCLUDERS));
        expectFalse(table.getRegions(0).isClassified());
        expectEq(0, table.getNumberOfSegments());
    }

    @Test
    void aWallOnTheFloorLeavesAContactLine() {
        // Arrange: walls that stand on the floor, cross it, hang under it and touch it at one point,
        // and a coplanar floor
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 4, 0.5, 0);
        scene.addRectangle(new Vector3Dd(1, 1, 0), new Vector3Dd(0, 2, 0), new Vector3Dd(0, 0, 1), 0.5, 0);
        scene.addRectangle(new Vector3Dd(2, 1, -1), new Vector3Dd(0, 0.5, 0), new Vector3Dd(0, 0, 3), 0.5, 0);
        scene.addRectangle(new Vector3Dd(3, 1, -1), new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1), 0.5, 0);
        scene.addTriangle(new Vector3Dd(3.5, 1, 0), new Vector3Dd(3.5, 2, 1), new Vector3Dd(3.5, 0, 1), 0.5, 0);
        scene.addFloor(1, 1, 0, 1, 0.5, 0);

        // Act
        locate(scene, false);

        // Assert
        final DiscontinuityTable table = scene.getMeshes().get(0).getDiscontinuities();
        expectEq(2, table.getNumberOfSegments());
        for ( int i = 0; i < 2; i++ ) {
            final Vector3Dd a = endOf(scene, i, false);
            final Vector3Dd b = endOf(scene, i, true);
            expectTrue(table.getSegment(i).getType() == DiscontinuitySegment.Type.D0);
            expectEq(0, table.getSegment(i).getLevel());
            expectEq(-1, table.getSegment(i).getSource());
            expectEq(i + 1, table.getSegment(i).getGenerator());
            expectNear(1.0 + i, a.x(), 1.0e-9);
            expectNear(1.0 + i, b.x(), 1.0e-9);
            expectNear(i == 0 ? 2.0 : 0.5, a.distance(b), 1.0e-9);
        }
    }

    @Test
    void collinearContactLinesAreMergedAndTheBoundaryOnesDropped() {
        // Arrange: two walls that overlap in [1.5, 2], one apart on the same line, and one on the floor's edge
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 4, 0.5, 0);
        scene.addRectangle(new Vector3Dd(1, 0.5, 0), new Vector3Dd(0, 1.5, 0), new Vector3Dd(0, 0, 1), 0.5, 0);
        scene.addRectangle(new Vector3Dd(1, 3, 0), new Vector3Dd(0, 0.5, 0), new Vector3Dd(0, 0, 1), 0.5, 0);
        scene.addRectangle(new Vector3Dd(1, 1.5, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1), 0.5, 0);
        scene.addRectangle(new Vector3Dd(4, 1, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1), 0.5, 0);

        // Act
        locate(scene, false);

        // Assert: [0.5, 2.5] of the walls 1 and 3, and [3, 3.5] of the wall 2
        final DiscontinuityTable table = scene.getMeshes().get(0).getDiscontinuities();
        expectEq(2, table.getNumberOfSegments());
        expectEq(1, table.getSegment(0).getGenerator());
        expectEq(2, table.getSegment(1).getGenerator());
        expectNear(2.0, endOf(scene, 0, false).distance(endOf(scene, 0, true)), 1.0e-9);
        expectNear(0.5, endOf(scene, 1, false).distance(endOf(scene, 1, true)), 1.0e-9);
    }
}
