package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class _PolyhedralBoundedSolidFaceValidatorTest
{
    /** Face 1 of a lamina with the given contour */
    private static _PolyhedralBoundedSolidFace createLamina(double... xyz)
    {
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();
        int n = xyz.length/3;
        PolyhedralBoundedSolidEulerOperators.mvfs(
            solid, new Vector3Dd(xyz[0], xyz[1], xyz[2]), 1, 1);
        for ( int i = 1; i < n; i++ ) {
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, i, i + 1,
                new Vector3Dd(xyz[3*i], xyz[3*i+1], xyz[3*i+2]));
        }
        PolyhedralBoundedSolidEulerOperators.mef(solid, 1, 1, n, n - 1, 1, 2, 2);
        return solid.findFace(1);
    }

    @Test
    void given_theFacesOfABox_when_validated_then_areRight()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = new Box(1, 2, 3).exportToPolyhedralBoundedSolid();

        // Action
        double area = 0;
        boolean degenerate = false;
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            area += _PolyhedralBoundedSolidFaceValidator.faceArea(face);
            degenerate = degenerate ||
                _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face);
        }

        // Assert
        assertThat(area).isCloseTo(22, within(1e-9));
        assertThat(degenerate).isFalse();
    }

    @Test
    void given_aWarpedFace_when_validated_then_isDegenerate()
    {
        // 1. Arrange
        _PolyhedralBoundedSolidFace face =
            createLamina(0, 0, 0, 1, 0, 0, 1, 1, 0.5, 0, 1, 0);

        // Action
        boolean degenerate = _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face);

        // Assert
        assertThat(degenerate).isTrue();
    }

    @Test
    void given_aFaceWithoutArea_when_validated_then_isDegenerate()
    {
        // 1. Arrange
        _PolyhedralBoundedSolidFace face = createLamina(0, 0, 0, 1, 0, 0, 2, 0, 0);

        // Action
        boolean degenerate = _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face);

        // Assert
        assertThat(degenerate).isTrue();
    }

    /**
    Square with a notch which goes from the top side to the given height over
    the bottom side
    */
    @ParameterizedTest
    @CsvSource({ "0.5,false", "0.01,false", "0.0000001,true" })
    void given_aNotchNearTheOppositeSide_when_validated_then_isDegenerateIfTheyTouch(
        double gap, boolean expected)
    {
        // 1. Arrange
        _PolyhedralBoundedSolidFace face = createLamina(0, 0, 0, 1, 0, 0, 1, 1, 0,
            0.7, 1, 0, 0.5, gap, 0, 0.3, 1, 0, 0, 1, 0);

        // Action
        boolean degenerate = _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face);

        // Assert
        assertThat(degenerate).isEqualTo(expected);
    }

    /**
    A square of side 2 with the points (1,0) and (2,1) twice: the edges
    without length are far from each other, and touch only their neighbours
    */
    @Test
    void given_edgesWithoutLength_when_validated_then_onlyTheirDistanceToTheOthersMatters()
    {
        // 1. Arrange
        _PolyhedralBoundedSolidFace face = createLamina(0, 0, 0, 1, 0, 0, 1, 0, 0, 2, 0, 0,
            2, 1, 0, 2, 1, 0, 2, 2, 0, 0, 2, 0);

        // Action
        boolean isClose = _PolyhedralBoundedSolidFaceValidator.hasCloseNonAdjacentEdges(face,
            PolyhedralBoundedSolidNumericPolicy.forFace(face));

        // Assert
        assertThat(isClose).isFalse();
        assertThat(_PolyhedralBoundedSolidFaceValidator.faceArea(face)).isCloseTo(4, within(1e-9));
    }
}
