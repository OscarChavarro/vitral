package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
Covers same-shell face/loop movement operators that convert faces to
interior rings and back.

<p>Traceability: [MANT1988] Ch. 9.2.4 global manipulations and
Ch. 11.5 high-level Euler operator family, especially the KFMRH/MFKRH
same-shell case.</p>
 */
class PolyhedralBoundedSolidKimrhMikrhTest
{
    @Test
    void given_boxSolid_when_lkimrh_then_faceIsRemovedAndItsLoopBecomesInnerLoop()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidFace face1 = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidFace face2 = solid.getPolygonsList().get(1);
        _PolyhedralBoundedSolidLoop migratedLoop = face2.getBoundariesList().get(0);
        _PolyhedralBoundedSolidHalfEdge migratedHalfEdge =
            migratedLoop.getBoundaryStartHalfEdge();
        int faceCountBefore = solid.getPolygonsList().size();
        int face1LoopsBefore = face1.getBoundariesList().size();
        int face2LoopsBefore = face2.getBoundariesList().size();
        int removedFaceId = face2.getId();

        // Action
        PolyhedralBoundedSolidEulerOperators.lkimrh(solid, face1, face2);

        // Assert
        assertThat(solid.getPolygonsList().size()).isEqualTo(faceCountBefore - 1);
        assertThat(solid.findFace(removedFaceId)).isNull();
        assertThat(face1.getBoundariesList().size())
            .isEqualTo(face1LoopsBefore + face2LoopsBefore);
        assertThat(migratedHalfEdge.getParentLoop().getParentFace()).isSameAs(face1);
        assertThat(migratedHalfEdge.getParentLoop()).isNotSameAs(migratedLoop);
        assertThat(faceContainsLoop(face1, migratedHalfEdge.getParentLoop())).isTrue();
    }

    @Test
    void given_faceWithInnerLoop_when_lmikrh_then_innerLoopBecomesNewFaceOuterLoop()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidFace face1 = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidFace face2 = solid.getPolygonsList().get(1);
        _PolyhedralBoundedSolidLoop loopToPromote = face2.getBoundariesList().get(0);

        PolyhedralBoundedSolidEulerOperators.lkimrh(solid, face1, face2);
        int facesAfterLkimrh = solid.getPolygonsList().size();
        int newFaceId = solid.getMaxFaceId() + 1;

        // Action
        _PolyhedralBoundedSolidFace newFace = PolyhedralBoundedSolidEulerOperators.lmikrh(solid, loopToPromote,
            newFaceId);

        // Assert
        assertThat(newFace).isNotNull();
        assertThat(newFace.getId()).isEqualTo(newFaceId);
        assertThat(solid.getPolygonsList().size()).isEqualTo(facesAfterLkimrh + 1);
        assertThat(loopToPromote.getParentFace()).isSameAs(newFace);
        assertThat(newFace.getBoundariesList().size()).isEqualTo(1);
        assertThat(newFace.getBoundariesList().get(0)).isSameAs(loopToPromote);
        assertThat(faceContainsLoop(face1, loopToPromote)).isFalse();
    }

    private static boolean faceContainsLoop(_PolyhedralBoundedSolidFace face,
        _PolyhedralBoundedSolidLoop loop)
    {
        int i;
        for ( i = 0; i < face.getBoundariesList().size(); i++ ) {
            if ( face.getBoundariesList().get(i) == loop ) {
                return true;
            }
        }
        return false;
    }
}
