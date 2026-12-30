package vsdk.toolkit.render.globalIllumination.galerkin.formFactors;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinSolver;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinBasisType;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The coupling coefficients of a link against analytic form factors, and the
links that carry no light.
*/
class FormFactorStrategyTest {
    private static final double EPSILON = 1.0e-6;

    /** The form factor between two parallel unit squares that face each other at a distance */
    private static double parallelSquaresAt(double distance) {
        final double x = 1.0 / distance;
        final double s = 1.0 + x * x;
        return 2.0 / (Math.PI * x * x) * (
            Math.log(s / Math.sqrt(s + x * x))
            + 2.0 * x * Math.sqrt(s) * Math.atan(x / Math.sqrt(s))
            - 2.0 * x * Math.atan(x));
    }

    /** Two unit squares that face each other at a distance, or, at distance 0, two that share an edge */
    private static void twoSquares(GalerkinTestScene scene, GalerkinSolver solver, double distance, GalerkinBasisType basis, double emittance) {
        scene.addFloor(0, 0, 0, 1, 0.5, emittance);
        if ( distance == 0.0 ) {
            scene.addRectangle(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1), 0.5, emittance);
        } else {
            scene.addCeiling(0, 0, distance, 1, 0.5, emittance);
        }
        scene.groupFaces(1);
        scene.bind(solver);
        solver.getState().setBasisType(basis);
        solver.getState().setClustered(0);
        solver.getState().setExactVisibility(0);
        solver.initialize();
    }

    /** The link that brings light from the face source to the face receiver; give it back with releaseWork */
    private static Interaction linkOf(GalerkinSolver solver, int receiver, int source, double epsilon) {
        GalerkinState state = solver.getState();
        GalerkinElement receiverElement = state.topLevelElement(receiver);
        GalerkinElement sourceElement = state.topLevelElement(source);
        Interaction link = Interaction.createWork(state);
        link.setReceiverElement(receiverElement);
        link.setSourceElement(sourceElement);
        link.setNumberOfBasisFunctionsOnReceiver(receiverElement.getBasisSize());
        link.setNumberOfBasisFunctionsOnSource(sourceElement.getBasisSize());
        FormFactorStrategy.computeAreaToAreaFormFactorVisibility(
            state.getVisibilityWorkspace(), state.getFormFactorWorkspace(), state.getSceneWorld(), true, false,
            link, state, epsilon);
        return link;
    }

    private static double coefficient(final Interaction link, int index) {
        return link.getK(index);
    }

    @Test
    void theCoefficientsAreTheAnalyticFormFactors() {
        // Arrange
        final GalerkinBasisType[] types = {GalerkinBasisType.GALERKIN_CONSTANT, GalerkinBasisType.GALERKIN_CUBIC};
        expectNear(GalerkinTestScene.parallelSquares(), parallelSquaresAt(1.0), 1.0e-6);
        for ( int distance = 1; distance < 4; distance++ ) {
            for ( int t = 0; t < 2; t++ ) {
                GalerkinTestScene scene = new GalerkinTestScene();
                GalerkinSolver solver = new GalerkinSolver();
                twoSquares(scene, solver, distance, types[t], Math.PI);

                // Act: unit areas, so the coefficient is the form factor in both senses
                Interaction there = linkOf(solver, 0, 1, EPSILON);
                final double k = coefficient(there, 0);
                Interaction back = linkOf(solver, 1, 0, EPSILON);

                // Assert
                expectNear(parallelSquaresAt(distance), k, 0.002);
                expectNear(k, coefficient(back, 0), 0.002);
                expectEq(255, there.getVisibility() & 255);
                Interaction.releaseWork(there);
                Interaction.releaseWork(back);
                solver.destroy();
            }
        }
    }

    @Test
    void theErrorOfADarkSourceIsTheSpreadOfTheKernel() {
        // Arrange: without radiance in the source, the error is the one of a constant kernel
        double[] errors = {0, 0};
        for ( int a = 0; a < 2; a++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            twoSquares(scene, solver, 1 - a, GalerkinBasisType.GALERKIN_LINEAR, 0);

            // Act
            Interaction link = linkOf(solver, 0, 1, EPSILON);
            errors[a] = link.getDeltaK();
            Interaction.releaseWork(link);
            solver.destroy();
        }

        // Assert: between 0 and 1 as every form factor, and larger where the squares touch
        expectGt(errors[0], 0.0);
        expectGt(errors[1], errors[0]);
        expectLe(errors[1], 1.0);
    }

    @Test
    void anElementSendsNoLightToItself() {
        // Arrange
        final GalerkinBasisType[] types = {GalerkinBasisType.GALERKIN_CONSTANT, GalerkinBasisType.GALERKIN_LINEAR};
        final int[] coefficients = {1, 9};
        for ( int t = 0; t < 2; t++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            twoSquares(scene, solver, 1, types[t], Math.PI);

            // Act
            Interaction link = linkOf(solver, 0, 0, EPSILON);

            // Assert
            for ( int i = 0; i < coefficients[t]; i++ ) {
                expectDoubleEq(0.0, coefficient(link, i));
            }
            expectDoubleEq(0.0, link.getDeltaK());
            expectEq(0, (int)(link.getVisibility()));
            Interaction.releaseWork(link);
            solver.destroy();
        }
    }

    @Test
    void nodesNearerThanTheToleranceDoNotInteract() {
        // Arrange: every point of a square is at less than 2 from every point of the
        // other one. The second time, the warnings are kept for later
        ArrayList<GalerkinElement> pairs = new ArrayList<>();
        for ( int deferred = 0; deferred < 2; deferred++ ) {
            GalerkinTestScene scene = new GalerkinTestScene();
            GalerkinSolver solver = new GalerkinSolver();
            twoSquares(scene, solver, 1, GalerkinBasisType.GALERKIN_CONSTANT, Math.PI);
            if ( deferred == 1 ) {
                solver.getState().getFormFactorWorkspace().setDeferredNodesTooClose(pairs);
            }

            // Act
            Interaction link = linkOf(solver, 0, 1, 2.0);

            // Assert
            expectDoubleEq(0.0, coefficient(link, 0));
            expectEq(0, (int)(link.getVisibility()));
            if ( deferred == 0 ) {
                expectEq(0, pairs.size());
            } else {
                expectGe(pairs.size(), 2);
                expectTrue(pairs.get(0) == solver.getTopLevelElement(0));
                expectTrue(pairs.get(1) == solver.getTopLevelElement(1));
            }
            Interaction.releaseWork(link);
            solver.destroy();
        }
    }
}
