package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.BrepMeasures;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Editing services of the boundary representation: maximal faces, welding of
vertices and gluing of loops. Each case adds something redundant to a box and
checks that the box is recovered.
*/
class PolyhedralBoundedSolidTopologyEditingTest
{
    private PolyhedralBoundedSolid solid;
    private _PolyhedralBoundedSolidFace face;
    private _PolyhedralBoundedSolidHalfEdge start;
    private Vector3Dd corner;
    private Vector3Dd diagonal;

    @BeforeEach
    void createBox()
    {
        solid = new Box(1, 2, 3).exportToPolyhedralBoundedSolid();
        face = solid.getPolygonsList().get(0);
        start = face.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        corner = start.getStartingVertex().getPosition();
        diagonal = start.next().next().getStartingVertex().getPosition().subtract(corner);
    }

    private void assertIsTheBox()
    {
        assertThat(solid.getPolygonsList().size()).isEqualTo(6);
        assertThat(solid.getEdgesList().size()).isEqualTo(12);
        assertThat(solid.getVerticesList().size()).isEqualTo(8);
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isTrue();
        assertThat(BrepMeasures.volume(solid)).isCloseTo(6, within(1e-9));
    }

    @Test
    void given_aDividedFaceAndEdge_when_maximizeFaces_then_bothAreRemoved()
    {
        // 1. Arrange
        PolyhedralBoundedSolidEulerOperators.lmef(
            solid, start, start.next().next(), solid.getMaxFaceId() + 1);
        _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(0);
        Vector3Dd middle = edge.getRightHalf().getStartingVertex().getPosition().add(
            edge.getLeftHalf().getStartingVertex().getPosition()).multiply(0.5);
        PolyhedralBoundedSolidEulerOperators.lmev(solid, edge.getRightHalf(),
            edge.getLeftHalf().next(), solid.getMaxVertexId() + 1, middle);
        assertThat(solid.getEdgesList().size()).isEqualTo(14);

        // Action
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);
        PolyhedralBoundedSolidTopologyEditing.compactIds(solid);

        // Assert
        assertIsTheBox();
        assertThat(solid.getMaxVertexId()).isEqualTo(8);
        assertThat(solid.getMaxFaceId()).isEqualTo(6);
    }

    @Test
    void given_ringsWithASingleVertex_when_maximizeFaces_then_allAreRemoved()
    {
        // 1. Arrange
        // Three isolated vertices inside the same face
        int v = start.getStartingVertex().getId();
        for ( int i = 1; i <= 3; i++ ) {
            PolyhedralBoundedSolidEulerOperators.smev(solid, face.getId(), v, 100 + i,
                corner.add(diagonal.multiply(0.25*i)));
            PolyhedralBoundedSolidEulerOperators.kemr(solid, face.getId(), face.getId(),
                v, 100 + i, 100 + i, v);
        }
        assertThat(face.getBoundariesList().size()).isEqualTo(4);

        // Action
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);

        // Assert
        assertThat(face.getBoundariesList().size()).isEqualTo(1);
        assertIsTheBox();
    }

    @Test
    void given_aStrutInsideAFace_when_maximizeFaces_then_isRemoved()
    {
        // 1. Arrange
        PolyhedralBoundedSolidEulerOperators.smev(solid, face.getId(), start.getStartingVertex().getId(),
            100, corner.add(diagonal.multiply(0.5)));

        // Action
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);

        // Assert
        assertIsTheBox();
    }

    @Test
    void given_aStrutOfNoLength_when_welded_then_itsVertexIsRemoved()
    {
        // 1. Arrange
        PolyhedralBoundedSolidEulerOperators.lmev(solid, start, start, 100, corner);
        var context = PolyhedralBoundedSolidNumericPolicy.forSolid(solid);

        // Action
        int welded =
            PolyhedralBoundedSolidTopologyEditing.weldCoincidentVertices(solid, context);

        // Assert
        assertThat(welded).isEqualTo(1);
        assertIsTheBox();
    }

    @Test
    void given_anUnknownFaceOrWithoutRings_when_loopGlue_then_nothingChanges()
    {
        // Action
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, 999);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, null);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, face);

        // Assert
        assertIsTheBox();
    }

    @Test
    void given_twoBoxesWithACommonFace_when_theirLoopsAreGlued_then_becomeOneBox()
    {
        // 1. Arrange
        // [MANT1988].12.4.2: the faces in contact become two loops of one
        // face, and then their vertices and edges are identified
        PolyhedralBoundedSolid upper =
            new Box(new Vector3Dd(-0.5, -1, 1.5), new Vector3Dd(0.5, 1, 2.5))
                .exportToPolyhedralBoundedSolid();
        int top = faceAt(solid, 1.5);
        int bottom = faceAt(upper, 1.5);
        int facesOffset = solid.getMaxFaceId();
        solid.merge(upper);

        // Action
        PolyhedralBoundedSolidEulerOperators.kfmrh(solid, top, bottom + facesOffset);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, top);
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);

        // Assert
        assertThat(solid.getPolygonsList().size()).isEqualTo(6);
        assertThat(solid.getEdgesList().size()).isEqualTo(12);
        assertThat(solid.getVerticesList().size()).isEqualTo(8);
        assertThat(BrepMeasures.volume(solid)).isCloseTo(8, within(1e-9));
    }

    private static int faceAt(PolyhedralBoundedSolid solid, double z)
    {
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace candidate = solid.getPolygonsList().get(i);
            _PolyhedralBoundedSolidHalfEdge he =
                candidate.getBoundariesList().get(0).getBoundaryStartHalfEdge();
            boolean flat = true;
            for ( int j = 0; j < 4; j++ ) {
                flat = flat && Math.abs(he.getStartingVertex().getPosition().z() - z) < 1e-12;
                he = he.next();
            }
            if ( flat ) {
                return candidate.getId();
            }
        }
        throw new IllegalStateException("There is no face at z = " + z);
    }
}
