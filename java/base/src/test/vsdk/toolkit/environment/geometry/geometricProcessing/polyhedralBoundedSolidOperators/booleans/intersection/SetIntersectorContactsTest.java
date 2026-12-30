package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.HashSet;
import java.util.Set;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;

import static org.assertj.core.api.Assertions.assertThat;

/**
Contacts found by the generate stage ([MANT1988] Sec. 15.3): a vertex has
one contact at most, and both solids have the same position there.
 */
class SetIntersectorContactsTest
{
    private static _PolyhedralBoundedSolidSetIntersector.GenerationResult
    generate(CellSolid a, CellSolid b, double displacement)
    {
        PolyhedralBoundedSolid solidA = a.toSolid(new Matrix4x4d());
        PolyhedralBoundedSolid solidB = b.toSolid(
            PolyhedralBoundedSolidVolumeOracle.translation(displacement,
                -0.5 * displacement, 0.3 * displacement));

        _PolyhedralBoundedSolidOperator.setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(solidA, solidB));
        _PolyhedralBoundedSolidOperator.setIdNamespace(null);
        return _PolyhedralBoundedSolidSetIntersector.setOpGenerate(solidA,
            solidB, 1.0);
    }

    private static void assertContacts(
        _PolyhedralBoundedSolidSetIntersector.GenerationResult found,
        int vertexVertex, int vertexOfAOnFace, int vertexOfBOnFace)
    {
        Set<Object> vertices = new HashSet<Object>();
        int i;

        assertThat(found.sonvv()).hasSize(vertexVertex);
        assertThat(found.sonva()).hasSize(vertexOfAOnFace);
        assertThat(found.sonvb()).hasSize(vertexOfBOnFace);
        for ( i = 0; i < found.sonvv().size(); i++ ) {
            vertices.add(found.sonvv().get(i).getVa());
            vertices.add(found.sonvv().get(i).getVb());
            assertThat(found.sonvv().get(i).getVa().getPosition())
                .isEqualTo(found.sonvv().get(i).getVb().getPosition());
        }
        for ( i = 0; i < found.sonva().size(); i++ ) {
            vertices.add(found.sonva().get(i).getV());
        }
        for ( i = 0; i < found.sonvb().size(); i++ ) {
            vertices.add(found.sonvb().get(i).getV());
        }
        assertThat(vertices).hasSize(2 * vertexVertex + vertexOfAOnFace +
            vertexOfBOnFace);
    }

    @Test
    void given_equalCubes_when_generated_then_onlyTheirVerticesTouch()
    {
        // 1. Arrange
        CellSolid cube = CellSolid.ofBoxes(0, 0, 0, 1, 1, 1);

        // Action
        _PolyhedralBoundedSolidSetIntersector.GenerationResult exact =
            generate(cube, cube, 0.0);
        _PolyhedralBoundedSolidSetIntersector.GenerationResult displaced =
            generate(cube, cube, 1.0e-5);

        // Assert
        assertContacts(exact, 8, 0, 0);
        assertContacts(displaced, 8, 0, 0);
    }

    @Test
    void given_cubeOnTheCornerOfAnother_when_generated_then_edgesCrossOnce()
    {
        // 1. Arrange
        CellSolid below = CellSolid.ofBoxes(0, 0, 0, 2, 2, 1);
        CellSolid above = CellSolid.ofBoxes(1, 1, 1, 3, 3, 2);

        // Action
        _PolyhedralBoundedSolidSetIntersector.GenerationResult exact =
            generate(below, above, 0.0);
        _PolyhedralBoundedSolidSetIntersector.GenerationResult displaced =
            generate(below, above, 1.0e-5);

        // Assert
        // The two crossings of the edges, and a corner of each one inside
        // the face of the other
        assertContacts(exact, 2, 1, 1);
        assertContacts(displaced, 2, 1, 1);
    }

    @Test
    void given_crossedBars_when_generated_then_edgesPierceFaces()
    {
        // 1. Arrange
        CellSolid bar = CellSolid.ofBoxes(1, 1, 0, 2, 2, 4);
        CellSolid plate = CellSolid.ofBoxes(0, 0, 1, 4, 4, 2);

        // Action
        _PolyhedralBoundedSolidSetIntersector.GenerationResult found =
            generate(bar, plate, 0.0);

        // Assert
        assertContacts(found, 0, 8, 0);
    }
}
