package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;

import static org.assertj.core.api.Assertions.assertThat;

class PolyhedralBoundedSolidTopologySummaryTest
{
    @Test
    void given_box_when_summarized_then_itHasOneSphericalShell()
    {
        // 1. Arrange
        PolyhedralBoundedSolid box =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(
                1.0, 1.0, 1.0, 0.0, 0.0, 0.0);

        // Action
        PolyhedralBoundedSolidTopologySummary summary =
            PolyhedralBoundedSolidTopologySummary.from(box);

        // Assert
        assertThat(summary.getShellCount()).isEqualTo(1);
        assertThat(summary.getAdjustedEulerCharacteristic()).isEqualTo(2);
        assertThat(summary.isEveryFaceReachedExactlyOnce()).isTrue();
        assertThat(summary.getInvalidEdgeAdjacencyCount()).isZero();
        assertThat(summary.getShells().get(0)
            .isClosedOrientableEulerCompatible()).isTrue();
    }

    @Test
    void given_twoDisjointBoxes_when_summarized_then_eachShellHasChiTwo()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] pair =
            PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        pair[0].merge(pair[1]);

        // Action
        PolyhedralBoundedSolidTopologySummary summary =
            PolyhedralBoundedSolidTopologySummary.from(pair[0]);

        // Assert
        assertThat(summary.getShellCount()).isEqualTo(2);
        assertThat(summary.getAdjustedEulerCharacteristic()).isEqualTo(4);
        assertThat(summary.getShells())
            .extracting(
                PolyhedralBoundedSolidTopologySummary.Shell::
                    getAdjustedEulerCharacteristic)
            .containsExactly(2, 2);
    }

    @Test
    void given_throughTube_when_summarized_then_innerLoopsAdjustChiToZero()
    {
        // 1. Arrange
        PolyhedralBoundedSolid outer = createCylinder(2.0, 2.0, 0.0);
        PolyhedralBoundedSolid cutter = createCylinder(1.0, 2.2, -0.1);

        PolyhedralBoundedSolid tube = PolyhedralBoundedSolidModeler.setOp(
            outer, cutter, PolyhedralBoundedSolidModeler.SUBTRACT,
            false, true, false);

        boolean hasFaceWithInnerLoop = false;

        // Action
        PolyhedralBoundedSolidTopologySummary summary =
            PolyhedralBoundedSolidTopologySummary.from(tube);

        // Assert
        for ( int i = 0; i < tube.getPolygonsList().size(); i++ ) {
            if ( tube.getPolygonsList().get(i).getBoundariesList().size() > 1 ) {
                hasFaceWithInnerLoop = true;
                break;
            }
        }
        assertThat(hasFaceWithInnerLoop).isTrue();
        assertThat(summary.getShellCount()).isEqualTo(1);
        assertThat(summary.getAdjustedEulerCharacteristic()).isZero();
        assertThat(summary.getShells().get(0)
            .getAdjustedEulerCharacteristic()).isZero();
        assertThat(summary.hasUniversalContradiction()).isFalse();
    }

    @Test
    void given_duplicateFaceReference_when_summarized_then_reachabilityFails()
    {
        // 1. Arrange
        PolyhedralBoundedSolid box =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(
                1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        box.getPolygonsList().add(box.getPolygonsList().get(0));

        // Action
        PolyhedralBoundedSolidTopologySummary summary =
            PolyhedralBoundedSolidTopologySummary.from(box);

        // Assert
        assertThat(summary.isEveryFaceReachedExactlyOnce()).isFalse();
        assertThat(summary.hasUniversalContradiction()).isTrue();
    }

    private static PolyhedralBoundedSolid createCylinder(
        double radius, double height, double z)
    {
        PolyhedralBoundedSolid solid = PolyhedralBoundedSolidEulerConstructions
            .createCircularLamina(0.0, 0.0, radius, 0.0, 24);
        Matrix4x4d sweep = new Matrix4x4d();
        sweep = sweep.translation(0.0, 0.0, height);
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
            solid, solid.findFace(1), sweep);
        if ( z != 0.0 ) {
            Matrix4x4d translation = new Matrix4x4d();
            translation = translation.translation(0.0, 0.0, z);
            PolyhedralBoundedSolidModeler.applyTransformation(
                solid, translation);
        }
        return solid;
    }
}
