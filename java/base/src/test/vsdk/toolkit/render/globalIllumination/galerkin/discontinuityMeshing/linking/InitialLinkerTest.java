package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureDegree;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureFamily;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.TriangleCubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.VisibilityClassifier;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The initial links of a patch and the values a link keeps.
*/
class InitialLinkerTest {
    @Test
    void everyRootIsLinkedToTheRootsItFaces() {
        // Arrange: a floor, a ceiling, and a floor behind the first one
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, 1, 1, 0, 1);
        scene.addFloor(0, 0, -1, 1, 0.5, 0);
        scene.buildMeshes();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final TriangleCubatureRule rule = new TriangleCubatureRule(CubatureDegree.DEGREE_5, CubatureFamily.NON_PRODUCT);
        final VisibilityClassifier classifier = new VisibilityClassifier(false);

        // Act
        InitialLinker.linkReceiver(
            scene.getMeshes().get(0), scene.getMeshes(), rule, rule, classifier, scene.getVisibility(), scratch, 1.0e-6);

        // Assert
        double sum = 0.0;
        for ( int i = 0; i < 2; i++ ) {
            final TriangleElement root = scene.getMeshes().get(0).getRoot(i);
            expectEq(2, root.getNumberOfLinks());
            for ( int j = 0; j < 2; j++ ) {
                expectTrue(root.getLink(j).getReceiver() == root);
                expectTrue(root.getLink(j).getSource() == scene.getMeshes().get(1).getRoot(j));
                sum += 0.5 * root.getLink(j).getFormFactor();
            }
            expectEq(0, scene.getMeshes().get(1).getRoot(i).getNumberOfLinks());
        }
        expectNear(GalerkinTestScene.parallelSquares(), sum, 1.0e-3);
    }

    @Test
    void theVisibleFractionIsBetweenZeroAndOne() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.buildMeshes();
        TriangleElement root = scene.getMeshes().get(0).getRoot(0);

        // Act
        final TriangleLink half = new TriangleLink(root, root, 0.2, 0.1, 0.3, 0.4, ShadowRegions.Visibility.PARTIAL);
        final TriangleLink none = new TriangleLink(root, root, 0.2, 0.1, 0.3, 0.0, ShadowRegions.Visibility.PARTIAL);
        final TriangleLink over = new TriangleLink(root, root, 0.5, 0.1, 0.3, 0.4, ShadowRegions.Visibility.VISIBLE);

        // Assert
        expectDoubleEq(0.5, half.getVisibleFraction());
        expectDoubleEq(0.0, none.getVisibleFraction());
        expectDoubleEq(1.0, over.getVisibleFraction());
    }
}
