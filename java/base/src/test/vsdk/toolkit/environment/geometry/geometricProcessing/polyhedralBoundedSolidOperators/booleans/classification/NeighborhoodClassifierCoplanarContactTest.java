package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTestFixtures;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;

/**
Contacts of vertices with coplanar faces ([MANT1988] Ch. 15.6.1 and 15.6.2):
a vertex of one solid lies on a face of the other, or two faces overlap on
one plane. The resulting B-rep is valid and has the expected topology.

<p>Mapping to the figures of the book:</p>
<ul>
<li>Figure 15.9, pair with coplanar faces that touch: touching boxes.</li>
<li>Figure 15.10, vertex of A on an edge of the coplanar face of B: boxes
shifted half a unit.</li>
<li>Figure 15.11, partial overlap of coplanar faces: stacked blocks.</li>
<li>Figure 15.12, coplanar vertex with sectors that cross the boundary: the
L-shaped pair of Sec. 15.1.</li>
</ul>
*/
class NeighborhoodClassifierCoplanarContactTest
{
    @Test
    void given_touchingBoxes_when_runningUnion_then_resultIsOneGluedBox()
    {
        // 1. Arrange
        // Two unit cubes sharing a whole face. The regularised union is one
        // 2 x 1 x 1 box glued along the AonB- faces ([MANT1988] Eq. 15.2).
        // Until Stage D (Fable5.2Analysis.md B-04) the touching-only
        // preflight returned the two shells (Euler 4), which strict
        // validation rejects; this test used to assert that.
        PolyhedralBoundedSolid[] pair =
            PolyhedralBoundedSolidTestFixtures.createTouchingBoxPair();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            pair[0], pair[1], PolyhedralBoundedSolidModeler.UNION,
            false, true, false);

        // Assert
        double[] minmax = result.getMinMax();

        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateStrict(result)).isTrue();
        assertThat(result.getVerticesList().size()
            - result.getEdgesList().size()
            + result.getPolygonsList().size())
            .as("Euler characteristic of the glued box")
            .isEqualTo(2);
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(result))
            .isCloseTo(2.0, org.assertj.core.data.Offset.offset(1e-12));
        assertThat(minmax[0]).isEqualTo(-0.5);
        assertThat(minmax[3]).isEqualTo(1.5);
    }

    @Test
    void given_halfOffsetTouchingBoxes_when_runningUnion_then_brepIsValid()
    {
        // 1. Arrange
        // Two unit cubes sharing only part of their x=0.5 face (B is shifted
        // half a unit in z), so several vertices of B fall on the interior of
        // A's face — classic figure-15.10 vertex-on-edge case.
        PolyhedralBoundedSolid solidA = createBox(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        PolyhedralBoundedSolid solidB = createBox(1.0, 1.0, 1.0, 1.0, 0.0, 0.5);

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            solidA, solidB, PolyhedralBoundedSolidModeler.UNION, false);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
        // L-shaped extrusion: 12 vertices, 18 edges, 8 faces (V-E+F = 2).
        assertThat(result.getVerticesList().size()
            - result.getEdgesList().size()
            + result.getPolygonsList().size())
            .as("Euler characteristic for L-shaped union")
            .isEqualTo(2);
    }

    @Test
    void given_partiallyOverlappingFaces_when_runningIntersection_then_contactSliceProduced()
    {
        // 1. Arrange
        // Stacked half-overlap pair: shared face is a sub-rectangle of A's
        // top face and B's bottom face → figure 15.11 partial coplanar overlap.
        PolyhedralBoundedSolid[] pair = CsgSampleCorpusFixtures.createPair(
            CsgSampleCorpus.STACKED_BLOCKS);

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            pair[0], pair[1], PolyhedralBoundedSolidModeler.INTERSECTION,
            false);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
        // Contact lamina: 2 coincident polygons (top and bottom of zero-thickness slab)
        assertThat(result.getPolygonsList().size()).isEqualTo(2);
        assertThat(result.getVerticesList().size()).isEqualTo(4);
    }

    @Test
    void given_lShapedExternalContact_when_runningUnion_then_brepIsValid()
    {
        // 1. Arrange
        // L-shaped pair from MANT1988 §15.1 — its UNION exercises the
        // coplanar V/F path at the inner-corner vertex (figure 15.12 analog).
        PolyhedralBoundedSolid[] pair =
            SimpleTestGeometryLibrary.createTestObjectPairMANT1988_15_1();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            pair[0], pair[1], PolyhedralBoundedSolidModeler.UNION, false);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
        assertThat(result.getVerticesList().size()
            - result.getEdgesList().size()
            + result.getPolygonsList().size())
            .as("Euler characteristic for MANT1988 §15.1 union")
            .isEqualTo(2);
    }

    @Test
    void given_classicReferencePair_when_runningIntersection_then_brepRemainsValid()
    {
        // 1. Arrange
        // Several vertices coincide on the faces that the two solids share
        PolyhedralBoundedSolid[] pair =
            SimpleTestGeometryLibrary.createTestObjectPairMANT1988_15_1();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            pair[0], pair[1],
            PolyhedralBoundedSolidModeler.INTERSECTION, false);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
        assertThat(result.getPolygonsList().size()).isGreaterThan(0);
    }

    @Test
    void given_classicReferencePair_when_runningSubtract_then_brepRemainsValid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] pair =
            SimpleTestGeometryLibrary.createTestObjectPairMANT1988_15_1();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            pair[0], pair[1],
            PolyhedralBoundedSolidModeler.SUBTRACT, false);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
        assertThat(result.getPolygonsList().size()).isGreaterThan(0);
    }

    private static PolyhedralBoundedSolid createBox(
        double sx, double sy, double sz, double tx, double ty, double tz)
    {
        Box box = new Box(new Vector3Dd(sx, sy, sz));
        PolyhedralBoundedSolid solid = box.exportToPolyhedralBoundedSolid();
        Matrix4x4d translation = new Matrix4x4d();
        translation = translation.translation(tx, ty, tz);
        PolyhedralBoundedSolidModeler.applyTransformation(solid, translation);
        return solid;
    }
}
