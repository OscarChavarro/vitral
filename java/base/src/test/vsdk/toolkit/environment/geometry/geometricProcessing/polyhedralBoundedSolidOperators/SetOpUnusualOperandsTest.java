package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.volume.Prism;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTestFixtures;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

/**
Set operations on operands which need a previous repair, or are empty.
*/
class SetOpUnusualOperandsTest
{
    private static void expectVolume(double expected, PolyhedralBoundedSolid a, PolyhedralBoundedSolid b, int operation)
    {
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(a, b, operation, false, true, true);
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(result)).isCloseTo(expected, within(1e-9));
    }

    @Test
    void given_anOperandWithARepeatedVertex_when_operated_then_itIsWelded()
    {
        // 1. Arrange
        // An edge without length on a corner of the first box
        PolyhedralBoundedSolid a = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        PolyhedralBoundedSolid b = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.5, 0.25, 0.125);
        _PolyhedralBoundedSolidHalfEdge he =
            a.getPolygonsList().get(2).getBoundariesList().get(0).getBoundaryStartHalfEdge();
        PolyhedralBoundedSolidEulerOperators.lmev(
            a, he, he, a.getMaxVertexId() + 1, he.getStartingVertex().getPosition());
        double common = 0.5 * 0.75 * 0.875;

        // Action / Assert
        expectVolume(common, a, b, PolyhedralBoundedSolidModeler.INTERSECTION);
        expectVolume(2 - common, a, b, PolyhedralBoundedSolidModeler.UNION);
        expectVolume(1 - common, a, b, PolyhedralBoundedSolidModeler.SUBTRACT);
        assertThat(a.getVerticesList().size()).isEqualTo(9);
    }

    @Test
    void given_anEmptyOperand_when_operated_then_itIsTheEmptySet()
    {
        // 1. Arrange
        PolyhedralBoundedSolid box = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 2.0, 3.0, 0.0, 0.0, 0.0);
        PolyhedralBoundedSolid empty = new PolyhedralBoundedSolid();

        // Action / Assert
        expectVolume(6, box, empty, PolyhedralBoundedSolidModeler.UNION);
        expectVolume(6, empty, box, PolyhedralBoundedSolidModeler.UNION);
        expectVolume(0, empty, empty, PolyhedralBoundedSolidModeler.UNION);
        expectVolume(0, box, empty, PolyhedralBoundedSolidModeler.INTERSECTION);
        expectVolume(0, empty, box, PolyhedralBoundedSolidModeler.INTERSECTION);
        expectVolume(6, box, empty, PolyhedralBoundedSolidModeler.SUBTRACT);
        expectVolume(0, empty, box, PolyhedralBoundedSolidModeler.SUBTRACT);
    }

    // A square prism whose corner (1, 1) is cut by a face narrower than the
    // tolerance: its two vertices are one for the operation
    @Test
    void given_anOperandWithAFaceTooNarrow_when_operated_then_itsVerticesAreWelded()
    {
        // 1. Arrange
        double cut = 1e-11;
        ArrayList<Vector2Dd> base = new ArrayList<Vector2Dd>();
        base.add(new Vector2Dd(0, 0));
        base.add(new Vector2Dd(1, 0));
        base.add(new Vector2Dd(1, 1 - cut));
        base.add(new Vector2Dd(1 - cut, 1));
        base.add(new Vector2Dd(0, 1));
        Prism prism = new Prism(base, 2);
        PolyhedralBoundedSolid a = prism.exportToPolyhedralBoundedSolid();
        PolyhedralBoundedSolid b = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 3.0, 9.0, 1.0, 0.5, 0.0);

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            a, b, PolyhedralBoundedSolidModeler.INTERSECTION, false, true, true);

        // Assert
        assertThat(a.getVerticesList().size()).isEqualTo(10);
        assertThat(result.getVerticesList().size()).isEqualTo(8);
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(result)).isCloseTo(1, within(1e-9));
    }

    @Test
    void given_crossingBoxes_when_theOperationIsUnknown_then_isRejected()
    {
        // 1. Arrange
        PolyhedralBoundedSolid a = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        PolyhedralBoundedSolid b = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.5, 0.25, 0.125);

        // Action / Assert
        assertThatThrownBy(() -> PolyhedralBoundedSolidModeler.setOp(a, b, 99)).isInstanceOf(SolidOperationFailedException.class);
    }
}
