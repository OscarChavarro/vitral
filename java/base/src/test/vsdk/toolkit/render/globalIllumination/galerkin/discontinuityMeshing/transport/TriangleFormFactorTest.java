package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureDegree;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureFamily;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.TriangleCubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The links between triangle elements: form factors against analytic values,
reciprocity and shadow rays.
*/
class TriangleFormFactorTest {
    private static final double EPSILON = 1.0e-6;

    /** The sum of the form factors of the links from every root of a mesh to every root of another, by receiver area */
    private static double formFactorBetween(GalerkinTestScene scene, int receiver, int source, boolean withRegions, WorkerScratch scratch) {
        final TriangleCubatureRule rule = new TriangleCubatureRule(CubatureDegree.DEGREE_5, CubatureFamily.NON_PRODUCT);
        final VisibilityClassifier classifier = new VisibilityClassifier(withRegions);
        double sum = 0.0;
        double area = 0.0;
        for ( int i = 0; i < scene.getMeshes().get(receiver).getNumberOfRoots(); i++ ) {
            TriangleElement r = scene.getMeshes().get(receiver).getRoot(i);
            area += r.getArea();
            for ( int j = 0; j < scene.getMeshes().get(source).getNumberOfRoots(); j++ ) {
                TriangleLink link = TriangleFormFactor.createLink(
                    r, scene.getMeshes().get(source).getRoot(j), rule, rule, classifier, scene.getVisibility(), scratch,
                    EPSILON);
                if ( link != null ) {
                    sum += r.getArea() * link.getFormFactor();
                    expectLe(link.getMinimumPointFormFactor(), link.getFormFactor());
                    expectGe(link.getMaximumPointFormFactor(), link.getFormFactor());
                }
            }
        }
        return sum / area;
    }

    @Test
    void facingUnitSquaresAtDistanceOne() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 1, 1, 0, 1);
        scene.buildMeshes();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());

        // Act
        final double formFactor = formFactorBetween(scene, 0, 1, false, scratch);

        // Assert: 7 x 7 shadow rays per link, 4 links
        expectNear(GalerkinTestScene.parallelSquares(), formFactor, 1.0e-3);
        expectEq(196, scratch.getShadowRays());
    }

    @Test
    void theFormFactorsAreReciprocal() {
        // Arrange: squares of side 1 and 2
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(-0.3, 0.2, 1.5, 2, 0, 1);
        scene.buildMeshes();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());

        // Act
        final double toLarge = formFactorBetween(scene, 0, 1, false, scratch);
        final double toSmall = formFactorBetween(scene, 1, 0, false, scratch);

        // Assert: A1 F12 = A2 F21
        expectGt(toLarge, 0.0);
        expectNear(1.0 * toLarge, 4.0 * toSmall, 1.0e-12);
    }

    @Test
    void aBlockedSourceGivesNoLink() {
        // Arrange: a square between that faces the source and hides it all
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 1, 1, 0, 1);
        scene.addFloor(-1, -1, 0.5, 3, 0, 0);
        scene.buildMeshes();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());

        // Act / Assert
        expectDoubleEq(0.0, formFactorBetween(scene, 0, 1, false, scratch));
    }

    @Test
    void aHalfBlockedSourceKeepsItsUnoccludedFormFactor() {
        // Arrange: an occluder over the half x < 0.5 of the receiver, just over it
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 1, 1, 0, 1);
        scene.addRectangle(new Vector3Dd(-1, -1, 0.001), new Vector3Dd(1.5, 0, 0), new Vector3Dd(0, 3, 0), 0, 0);
        scene.buildMeshes();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final TriangleCubatureRule rule = new TriangleCubatureRule(CubatureDegree.DEGREE_5, CubatureFamily.NON_PRODUCT);
        final VisibilityClassifier classifier = new VisibilityClassifier(false);

        // Act
        final TriangleLink link = TriangleFormFactor.createLink(
            scene.getMeshes().get(0).getRoot(0), scene.getMeshes().get(1).getRoot(0), rule, rule, classifier,
            scene.getVisibility(), scratch, EPSILON);

        // Assert
        expectTrue(link != null);
        expectDoubleEq(0.0, link.getMinimumPointFormFactor());
        expectGt(link.getVisibleFraction(), 0.0);
        expectLt(link.getVisibleFraction(), 1.0);
        expectNear(link.getFormFactor() / link.getUnoccludedFormFactor(), link.getVisibleFraction(), 1.0e-12);
        expectTrue(link.getVisibility() == ShadowRegions.Visibility.PARTIAL);
        expectTrue(link.getReceiver() == scene.getMeshes().get(0).getRoot(0));
        expectTrue(link.getSource() == scene.getMeshes().get(1).getRoot(0));
    }

    @Test
    void trustedLinksTraceNoRays() {
        // Arrange: a source of level 1 whose polygon has no regions on the receiver
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 1, 1, 0, 1);
        scene.buildMeshes();
        scene.getMeshes().get(1).setSourceLevel(1);
        scene.getMeshes().get(1).setSourcePolygonIndex(0);
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());

        // Act
        final double formFactor = formFactorBetween(scene, 0, 1, true, scratch);

        // Assert
        expectNear(GalerkinTestScene.parallelSquares(), formFactor, 1.0e-3);
        expectEq(0, scratch.getShadowRays());
    }

    @Test
    void facesThatLookAwayGiveNoLink() {
        // Arrange: both face up
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addFloor(0, 0, 1, 1, 0, 1);
        scene.buildMeshes();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());

        // Act / Assert
        expectDoubleEq(0.0, formFactorBetween(scene, 0, 1, false, scratch));
        expectDoubleEq(0.0, formFactorBetween(scene, 1, 0, false, scratch));
    }

    @Test
    void theFormFactorOfANearLargeSourceIsAtMostOne() {
        // Arrange: a source 100 times larger than its distance
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 0.01, 1, 0, 1);
        scene.buildMeshes();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final TriangleCubatureRule rule = new TriangleCubatureRule(CubatureDegree.DEGREE_5, CubatureFamily.NON_PRODUCT);
        final VisibilityClassifier classifier = new VisibilityClassifier(false);

        // Act
        double largest = 0.0;
        for ( int j = 0; j < 2; j++ ) {
            final TriangleLink link = TriangleFormFactor.createLink(
                scene.getMeshes().get(0).getRoot(0), scene.getMeshes().get(1).getRoot(j), rule, rule, classifier,
                scene.getVisibility(), scratch, EPSILON);
            expectTrue(link != null);
            largest = Math.max(largest, link.getMaximumPointFormFactor());
            expectNear(1.0, link.getVisibleFraction(), 1.0e-12);
        }

        // Assert
        expectDoubleEq(1.0, largest);
    }

    @Test
    void coincidentPointsSeeEachOther() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.buildMeshes();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final TriangleElement element = scene.getMeshes().get(0).getRoot(0);

        // Act / Assert
        expectTrue(TriangleFormFactor.unoccluded(
            new Vector3Dd(1, 1, 1), new Vector3Dd(1, 1, 1), element, element, scene.getVisibility(), scratch, EPSILON));
        expectEq(0, scratch.getShadowRays());
    }
}
