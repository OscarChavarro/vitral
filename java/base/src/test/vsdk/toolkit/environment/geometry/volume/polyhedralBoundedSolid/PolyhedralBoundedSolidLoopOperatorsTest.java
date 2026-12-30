package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Euler operators and `loopGlue` with arguments they can not use, and the
coincident loops that `maximizeFaces` glues.
*/
class PolyhedralBoundedSolidLoopOperatorsTest
{
    private static PolyhedralBoundedSolid createBox()
    {
        return PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
    }

    private static _PolyhedralBoundedSolidLoop outerLoop(PolyhedralBoundedSolid solid, int face)
    {
        return solid.getPolygonsList().get(face).getBoundariesList().get(0);
    }

    private static void expectBox(PolyhedralBoundedSolid solid)
    {
        assertThat(solid.getVerticesList().size()).isEqualTo(8);
        assertThat(solid.getEdgesList().size()).isEqualTo(12);
        assertThat(solid.getPolygonsList().size()).isEqualTo(6);
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isTrue();
    }

    private static _PolyhedralBoundedSolidFace faceWithPlane(PolyhedralBoundedSolid solid, double z, double normalZ, int skipped)
    {
        int left = skipped;
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            InfinitePlane plane = face.getContainingPlane();
            Vector3Dd normal = plane.getNormal();
            Vector3Dd p = face.getBoundariesList().get(0).getBoundaryStartHalfEdge().getStartingVertex().getPosition();
            if ( normal.z() * normalZ > 0.5 && Math.abs(p.z() - z) < 1.0e-9 ) {
                if ( left == 0 ) {
                    return face;
                }
                left--;
            }
        }
        return null;
    }

    // A ring with one vertex, on the given place of the face
    private static void addVertexRing(PolyhedralBoundedSolid solid, _PolyhedralBoundedSolidFace face, int vertexId,
        Vector3Dd position)
    {
        int start = outerLoop(solid, 0).getBoundaryStartHalfEdge().getStartingVertex().getId();
        PolyhedralBoundedSolidEulerOperators.smev(solid, face.getId(), start, vertexId, position);
        PolyhedralBoundedSolidEulerOperators.kemr(solid, face.getId(), face.getId(), start, vertexId, vertexId, start);
    }

    @Test
    void given_loopsWhichCanNotMove_when_lringmv_then_isRejected()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        PolyhedralBoundedSolid other = createBox();
        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidFace face2 = solid.getPolygonsList().get(1);
        _PolyhedralBoundedSolidLoop loop = outerLoop(solid, 0);

        // Action / Assert
        assertThat(PolyhedralBoundedSolidEulerOperators.lringmv(solid, null, face, true)).isFalse();
        assertThat(PolyhedralBoundedSolidEulerOperators.lringmv(solid, loop, null, true)).isFalse();
        assertThat(PolyhedralBoundedSolidEulerOperators.lringmv(
            solid, loop, other.getPolygonsList().get(0), true)).isFalse();
        assertThat(PolyhedralBoundedSolidEulerOperators.lringmv(solid, loop, face, false)).isFalse();
        assertThat(PolyhedralBoundedSolidEulerOperators.lringmv(solid, loop, face2, false)).isFalse();
        expectBox(solid);
    }

    @Test
    void given_aRing_when_lringmv_then_itsPlaceInTheFaceChanges()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidHalfEdge start = outerLoop(solid, 0).getBoundaryStartHalfEdge();
        Vector3Dd center = start.getStartingVertex().getPosition().add(
            start.next().next().getStartingVertex().getPosition()).multiply(0.5);
        addVertexRing(solid, face, 100, center);
        _PolyhedralBoundedSolidLoop outer = face.getBoundariesList().get(0);
        _PolyhedralBoundedSolidLoop ring = face.getBoundariesList().get(1);

        // Action / Assert
        assertThat(PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, face, false)).isTrue();
        assertThat(face.getBoundariesList().get(0)).isEqualTo(outer);
        assertThat(PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, face, true)).isTrue();
        assertThat(face.getBoundariesList().get(0)).isEqualTo(ring);
        assertThat(face.getBoundariesList().size()).isEqualTo(2);
    }

    @Test
    void given_aSolidWhichIsNotASkeleton_when_kvfs_then_itFails()
    {
        // 1. Arrange
        PolyhedralBoundedSolid box = createBox();
        PolyhedralBoundedSolid edge = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(edge, new Vector3Dd(0, 0, 0), 1, 1);
        PolyhedralBoundedSolidEulerOperators.smev(edge, 1, 1, 2, new Vector3Dd(1, 0, 0));

        // Action / Assert
        assertThatThrownBy(() -> PolyhedralBoundedSolidEulerOperators.kvfs(box)).isInstanceOf(VSDKFatalException.class);
        assertThatThrownBy(() -> PolyhedralBoundedSolidEulerOperators.kvfs(edge)).isInstanceOf(VSDKFatalException.class);
        expectBox(box);
        assertThat(edge.getEdgesList().size()).isEqualTo(1);
    }

    @Test
    void given_halfEdgesOfOtherPlaces_when_joined_then_theSolidStaysAsItWas()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        _PolyhedralBoundedSolidHalfEdge first = outerLoop(solid, 0).getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge other = outerLoop(solid, 1).getBoundaryStartHalfEdge();

        // Action / Assert
        assertThatThrownBy(() -> PolyhedralBoundedSolidEulerOperators.lmev(
            solid, first, first.next(), 100, new Vector3Dd(0, 0, 0))).isInstanceOf(VSDKFatalException.class);
        PolyhedralBoundedSolidEulerOperators.lmekr(solid, first, first.next());
        PolyhedralBoundedSolidEulerOperators.lmekr(solid, first, other);
        expectBox(solid);
    }

    @Test
    void given_halfEdgesWithoutLoopOrVertex_when_lmef_then_thereIsNoNewFace()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        _PolyhedralBoundedSolidLoop loop = outerLoop(solid, 0);
        _PolyhedralBoundedSolidHalfEdge first = loop.getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge opposite = first.next().next();
        _PolyhedralBoundedSolidVertex vertex = first.getStartingVertex();

        // Action / Assert
        first.setStartingVertex(null);
        assertThat(PolyhedralBoundedSolidEulerOperators.lmef(solid, first, opposite, 100)).isNull();
        first.setStartingVertex(vertex);
        first.setParentLoop(null);
        assertThat(PolyhedralBoundedSolidEulerOperators.lmef(solid, first, opposite, 100)).isNull();
        first.setParentLoop(loop);
        expectBox(solid);
    }

    @Test
    void given_aFaceWithARing_when_joinedAsARing_then_isRejected()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidHalfEdge start = outerLoop(solid, 0).getBoundaryStartHalfEdge();
        addVertexRing(solid, face, 100, start.getStartingVertex().getPosition().add(
            start.next().next().getStartingVertex().getPosition()).multiply(0.5));

        // Action
        boolean joined = PolyhedralBoundedSolidEulerOperators.lkfmrh(
            solid, solid.getPolygonsList().get(1), face);

        // Assert
        assertThat(joined).isFalse();
        assertThat(solid.getPolygonsList().size()).isEqualTo(6);
        assertThat(face.getBoundariesList().size()).isEqualTo(2);

        // Action: the ring becomes the outer loop of a new face
        _PolyhedralBoundedSolidLoop ring = face.getBoundariesList().get(1);
        _PolyhedralBoundedSolidFace created =
            PolyhedralBoundedSolidEulerOperators.lmikrh(solid, ring, 50);

        // Assert
        assertThat(created.getId()).isEqualTo(50);
        assertThat(created.getBoundariesList().get(0)).isEqualTo(ring);
        assertThat(face.getBoundariesList().size()).isEqualTo(1);
        assertThat(solid.getPolygonsList().size()).isEqualTo(7);
    }

    @Test
    void given_facesWithoutTwoLoopsThatMatch_when_glued_then_theSolidStaysAsItWas()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        PolyhedralBoundedSolid withRing = createBox();
        _PolyhedralBoundedSolidFace face = withRing.getPolygonsList().get(0);
        _PolyhedralBoundedSolidHalfEdge start = outerLoop(withRing, 0).getBoundaryStartHalfEdge();
        addVertexRing(withRing, face, 100, start.getStartingVertex().getPosition().add(
            start.next().next().getStartingVertex().getPosition()).multiply(0.5));
        _PolyhedralBoundedSolidFace none = null;

        // Action
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, 999);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, none);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, solid.getPolygonsList().get(0).getId());
        PolyhedralBoundedSolidTopologyEditing.loopGlue(withRing, face);

        // Assert
        expectBox(solid);
        assertThat(face.getBoundariesList().size()).isEqualTo(2);
        assertThat(withRing.getVerticesList().size()).isEqualTo(9);
    }

    @Test
    void given_ringsOfOneVertex_when_glued_then_theyAreRemoved()
    {
        // 1. Arrange
        // Two rings on the same place, a ring on a corner, and the same one as the first loop
        PolyhedralBoundedSolid twoRings = createBox();
        _PolyhedralBoundedSolidFace face1 = twoRings.getPolygonsList().get(0);
        _PolyhedralBoundedSolidHalfEdge start = outerLoop(twoRings, 0).getBoundaryStartHalfEdge();
        Vector3Dd center = start.getStartingVertex().getPosition().add(
            start.next().next().getStartingVertex().getPosition()).multiply(0.5);
        addVertexRing(twoRings, face1, 100, center);
        addVertexRing(twoRings, face1, 101, center);
        PolyhedralBoundedSolid corner = createBox();
        _PolyhedralBoundedSolidFace face2 = corner.getPolygonsList().get(0);
        addVertexRing(corner, face2, 100, start.getStartingVertex().getPosition());
        PolyhedralBoundedSolid cornerFirst = createBox();
        _PolyhedralBoundedSolidFace face3 = cornerFirst.getPolygonsList().get(0);
        addVertexRing(cornerFirst, face3, 100, start.getStartingVertex().getPosition());
        PolyhedralBoundedSolidEulerOperators.lringmv(
            cornerFirst, face3.getBoundariesList().get(1), face3, true);

        // Action
        PolyhedralBoundedSolidTopologyEditing.loopGlue(twoRings, face1);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(corner, face2);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(cornerFirst, face3);

        // Assert
        assertThat(face1.getBoundariesList().size()).isEqualTo(1);
        assertThat(face1.getBoundariesList().get(0).getHalfEdgesList().size()).isEqualTo(4);
        assertThat(face2.getBoundariesList().size()).isEqualTo(1);
        assertThat(face2.getBoundariesList().get(0).getHalfEdgesList().size()).isEqualTo(4);
        assertThat(face3.getBoundariesList().size()).isEqualTo(1);
        assertThat(face3.getBoundariesList().get(0).getHalfEdgesList().size()).isEqualTo(4);
    }

    @Test
    void given_aColumnThroughAFace_when_maximized_then_theColumnIsAShellOfItsOwn()
    {
        // 1. Arrange
        // The upper face of a box has two coincident rings (a box above and one
        // below), and there is a third box over the same place
        PolyhedralBoundedSolid solid = createBox();
        PolyhedralBoundedSolid below = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.25);
        PolyhedralBoundedSolid above = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 1.0, 0.0, 0.0, 1.0);
        PolyhedralBoundedSolid third = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75);
        solid.merge(below);
        solid.merge(above);
        solid.merge(third);
        _PolyhedralBoundedSolidFace top = faceWithPlane(solid, 0.5, 1.0, 0);
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solid, top, faceWithPlane(solid, 0.5, 1.0, 1));
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solid, top, faceWithPlane(solid, 0.5, -1.0, 0));
        assertThat(top.getBoundariesList().size()).isEqualTo(3);

        // Action
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);

        // Assert: the third box is over the first one, whose upper face is now its ring
        PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary.from(solid);
        assertThat(solid.getVerticesList().size()).isEqualTo(24);
        assertThat(solid.getEdgesList().size()).isEqualTo(36);
        assertThat(solid.getPolygonsList().size()).isEqualTo(17);
        assertThat(summary.getShellCount()).isEqualTo(2);
        assertThat(summary.getAdjustedEulerCharacteristic()).isEqualTo(4);
        assertThat(_PolyhedralBoundedSolidTopologicalValidator.validateTopologicalIntegrity(solid)).isTrue();
    }
}
