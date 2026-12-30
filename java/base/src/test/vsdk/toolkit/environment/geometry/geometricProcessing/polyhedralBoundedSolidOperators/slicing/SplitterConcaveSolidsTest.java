package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.Prism;
import vsdk.toolkit.environment.geometry.volume.Tube;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTestFixtures;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Splits of solids with a hole and with several arms: the section has nested
loops, or one side has several pieces ([MANT1988] Ch. 14, section 14.8).
*/
class SplitterConcaveSolidsTest
{
    // The pieces are valid, as many as expected, with the volume expected
    private static void expectPieces(ArrayList<PolyhedralBoundedSolid> pieces, int count, double volume)
    {
        double total = 0;
        assertThat(pieces.size()).isEqualTo(count);
        for ( int i = 0; i < pieces.size(); i++ ) {
            assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(pieces.get(i))).isTrue();
            total += PolyhedralBoundedSolidVolumeOracle.solidVolume(pieces.get(i));
        }
        assertThat(total).isCloseTo(volume, within(1e-9));
    }

    private static void expectSplit(PolyhedralBoundedSolid solid, InfinitePlane plane, int countAbove,
        double fractionAbove, int countBelow)
    {
        // 1. Arrange
        ArrayList<PolyhedralBoundedSolid> above = new ArrayList<PolyhedralBoundedSolid>();
        ArrayList<PolyhedralBoundedSolid> below = new ArrayList<PolyhedralBoundedSolid>();
        double volume = PolyhedralBoundedSolidVolumeOracle.solidVolume(solid);

        // Action
        PolyhedralBoundedSolidModeler.split(solid, plane, above, below);

        // Assert
        expectPieces(above, countAbove, volume * fractionAbove);
        expectPieces(below, countBelow, volume * (1 - fractionAbove));
    }

    // A U: a base of 6 x 1 with two arms of 1 x 2
    private static Prism createU()
    {
        ArrayList<Vector2Dd> base = new ArrayList<Vector2Dd>();
        base.add(new Vector2Dd(0, 0));
        base.add(new Vector2Dd(6, 0));
        base.add(new Vector2Dd(6, 3));
        base.add(new Vector2Dd(5, 3));
        base.add(new Vector2Dd(5, 1));
        base.add(new Vector2Dd(1, 1));
        base.add(new Vector2Dd(1, 3));
        base.add(new Vector2Dd(0, 3));
        return new Prism(base, 2);
    }

    @Test
    void given_aTube_when_splitAcrossItsAxis_then_eachPartIsATube()
    {
        Tube tube = new Tube(0.5, 1, 2);
        PolyhedralBoundedSolid solid = tube.exportToPolyhedralBoundedSolid();

        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 0.5)), 1, 0.75, 1);
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 0, -1), new Vector3Dd(0, 0, 0.5)), 1, 0.25, 1);
    }

    @Test
    void given_aTube_when_splitAlongItsAxis_then_theHalvesAreEqual()
    {
        Tube tube = new Tube(0.5, 1, 2);
        PolyhedralBoundedSolid solid = tube.exportToPolyhedralBoundedSolid();

        expectSplit(solid, new InfinitePlane(new Vector3Dd(0.3, 0.7, 0).normalized(), new Vector3Dd(0, 0, 0)), 1, 0.5, 1);
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 0)), 1, 0.5, 1);
    }

    @Test
    void given_aU_when_itsArmsAreCut_then_theyAreShellsOfOneSolid()
    {
        Prism prism = createU();
        PolyhedralBoundedSolid solid = prism.exportToPolyhedralBoundedSolid();

        // The area of the U is 10, and each unit of an arm has 1
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 1, 0), new Vector3Dd(0, 2, 0)), 1, 0.2, 1);
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, -1, 0), new Vector3Dd(0, 2, 0)), 1, 0.8, 1);
        // Along the inner side of the base
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 1, 0), new Vector3Dd(0, 1, 0)), 1, 0.4, 1);
        expectSplit(solid, new InfinitePlane(new Vector3Dd(1, 0, 0), new Vector3Dd(1, 0, 0)), 1, 0.7, 1);
        expectSplit(solid, new InfinitePlane(new Vector3Dd(1, 0, 0), new Vector3Dd(3, 0, 0)), 1, 0.5, 1);
    }

    @Test
    void given_aSolidOfTwoShells_when_bothAreCut_then_theyStayTogetherOnEachSide()
    {
        PolyhedralBoundedSolid low = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 1, 1, 0, 0, 0);
        PolyhedralBoundedSolid high = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 1, 1, 3, 0, 0.25);
        PolyhedralBoundedSolid both = PolyhedralBoundedSolidModeler.setOp(low, high, PolyhedralBoundedSolidModeler.UNION);

        // Over the plane there are 0.4 of the first box and 0.65 of the second
        expectSplit(both, new InfinitePlane(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 0.1)), 1, 0.525, 1);
    }

    @Test
    void given_aSector_when_described_then_theTextHasItsClassificationAndSituation()
    {
        // 1. Arrange
        Tube tube = new Tube(0.5, 1, 2);
        PolyhedralBoundedSolid solid = tube.exportToPolyhedralBoundedSolid();
        _PolyhedralBoundedSolidSplitterSectorClassification sector = new _PolyhedralBoundedSolidSplitterSectorClassification();
        sector.setSector(solid.getPolygonsList().get(0).getBoundariesList().get(0).getBoundaryStartHalfEdge());

        // Action / Assert
        sector.setClassification(_PolyhedralBoundedSolidSectorClassification.ABOVE);
        sector.setSituation(_PolyhedralBoundedSolidSectorClassification.COPLANAR_FACE);
        sector.setWide(false);
        assertThat(sector.toString().contains(" ABOVE<COPLANAR_FACE>}")).isTrue();
        sector.setClassification(_PolyhedralBoundedSolidSectorClassification.BELOW);
        sector.setSituation(_PolyhedralBoundedSolidSectorClassification.INPLANE_EDGE);
        assertThat(sector.toString().contains(" BELOW<INPLANE_EDGE>}")).isTrue();
        sector.setClassification(_PolyhedralBoundedSolidSectorClassification.ON);
        sector.setSituation(_PolyhedralBoundedSolidSectorClassification.CROSSING_EDGE);
        sector.setWide(true);
        assertThat(sector.toString().contains(" ON (W) <CROSSING_EDGE>}")).isTrue();
        sector.setClassification(99);
        sector.setSituation(_PolyhedralBoundedSolidSectorClassification.UNDEFINED);
        sector.setWide(false);
        assertThat(sector.toString().contains("<INVALID!><UNDEFINED>}")).isTrue();
    }
}
