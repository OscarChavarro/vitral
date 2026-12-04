package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidGeometricValidator;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTestFixtures;

import static org.assertj.core.api.Assertions.assertThat;

/**
The generate stage makes one vertex of each contact, so the result of an
operation has no two vertices at the same position.
*/
class IntersectorWeldTest
{
    /**
    Two overlapping boxes produce an intersection ring.  After the boolean
    operation completes, the result must have no two vertices at the same
    position (within bigEpsilon).
    */
    @Test
    void given_overlappingBoxes_when_union_then_resultHasNoCoincidentVertices()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solidA =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(
                2.0, 2.0, 2.0, 0.0, 0.0, 0.0);
        PolyhedralBoundedSolid solidB =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(
                2.0, 2.0, 2.0, 1.0, 0.0, 0.0);

        StringBuilder msg = new StringBuilder();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            solidA, solidB, PolyhedralBoundedSolidModeler.UNION, false);

        // Assert
        assertThat(result).isNotNull();

        // Action
        boolean noCoincident = PolyhedralBoundedSolidGeometricValidator
            .validateNoCoincidentVertices(result,
                PolyhedralBoundedSolidNumericPolicy.forSolid(result), msg);

        // Assert
        assertThat(noCoincident)
            .as("result must have no coincident vertices: " + msg)
            .isTrue();
    }

    /**
    Subtraction of an overlapping box should also leave no coincident vertices.
    */
    @Test
    void given_overlappingBoxes_when_subtract_then_resultHasNoCoincidentVertices()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solidA =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(
                2.0, 2.0, 2.0, 0.0, 0.0, 0.0);
        PolyhedralBoundedSolid solidB =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(
                2.0, 2.0, 2.0, 1.0, 0.0, 0.0);

        StringBuilder msg = new StringBuilder();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            solidA, solidB, PolyhedralBoundedSolidModeler.SUBTRACT, false);

        // Assert
        assertThat(result).isNotNull();

        // Action
        boolean noCoincident = PolyhedralBoundedSolidGeometricValidator
            .validateNoCoincidentVertices(result,
                PolyhedralBoundedSolidNumericPolicy.forSolid(result), msg);

        // Assert
        assertThat(noCoincident)
            .as("result must have no coincident vertices: " + msg)
            .isTrue();
    }
}
