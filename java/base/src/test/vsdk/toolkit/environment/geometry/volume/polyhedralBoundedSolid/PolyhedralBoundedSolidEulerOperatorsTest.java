package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

import org.junit.jupiter.api.Test;

import java.util.ArrayList;
import java.util.Collections;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

import static org.assertj.core.api.Assertions.assertThat;

/**
Direct regression suite for the local and same-shell Euler operators.

<p>Traceability: [MANT1988] Ch. 9.2 skeletal/local/global
manipulations; Ch. 11.3 low-level Euler operators, including Programs
11.5-11.8 and the inverse-operator exercises; and Ch. 11.5 high-level
wrappers over the low-level operators.</p>
 */
class PolyhedralBoundedSolidEulerOperatorsTest
{
    @Test
    void given_emptySolid_when_mvfs_then_createsSkeletalHalfEdgeStructure()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();

        // Action
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(1.0, 2.0, 3.0), 7, 11);

        // Assert
        assertThat(solid.getPolygonsList().size()).isEqualTo(1);
        assertThat(solid.getVerticesList().size()).isEqualTo(1);
        assertThat(solid.getEdgesList().size()).isZero();
        assertThat(solid.getMaxVertexId()).isEqualTo(7);
        assertThat(solid.getMaxFaceId()).isEqualTo(11);

        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(0);
        _PolyhedralBoundedSolidHalfEdge halfEdge = loop.getBoundaryStartHalfEdge();

        assertThat(face.getParentSolid()).isSameAs(solid);
        assertThat(loop.getParentFace()).isSameAs(face);
        assertThat(loop.getHalfEdgesList().size()).isEqualTo(1);
        assertThat(halfEdge.getParentEdge()).isNull();
        assertThat(halfEdge.getParentLoop()).isSameAs(loop);
        assertThat(halfEdge.getStartingVertex()).isSameAs(solid.getVerticesList().get(0));
        assertThat(halfEdge.next()).isSameAs(halfEdge);
        assertThat(halfEdge.previous()).isSameAs(halfEdge);
    }

    @Test
    void given_skeletalSolid_when_lmevReceivesSameHalfEdge_then_createsStrut()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSkeletalSolid();
        _PolyhedralBoundedSolidHalfEdge seed =
            solid.findFace(1).getBoundariesList().get(0).getBoundaryStartHalfEdge();

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(solid, seed, seed, 2, new Vector3Dd(1.0, 0.0, 0.0));

        // Assert
        assertThat(solid.getPolygonsList().size()).isEqualTo(1);
        assertThat(solid.getEdgesList().size()).isEqualTo(1);
        assertThat(solid.getVerticesList().size()).isEqualTo(2);
        assertThat(solid.findFace(1).getBoundariesList().get(0).getHalfEdgesList().size())
            .isEqualTo(2);

        _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(0);
        assertThat(edge.getLeftHalf()).isNotNull();
        assertThat(edge.getRightHalf()).isNotNull();
        assertThat(edge.getLeftHalf().getParentLoop()).isSameAs(edge.getRightHalf().getParentLoop());
        assertThat(edge.getLeftHalf().mirrorHalfEdge()).isSameAs(edge.getRightHalf());
        assertThat(edge.getRightHalf().mirrorHalfEdge()).isSameAs(edge.getLeftHalf());
        assertThat(edge.getRightHalf().getStartingVertex().getId()).isEqualTo(2);
        assertThat(edge.getLeftHalf().getStartingVertex().getId()).isEqualTo(1);
    }

    @Test
    void given_strut_when_lkevKillsItsEdge_then_returnsToSkeletalState()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSkeletalSolid();
        _PolyhedralBoundedSolidHalfEdge seed =
            solid.findFace(1).getBoundariesList().get(0).getBoundaryStartHalfEdge();
        PolyhedralBoundedSolidEulerOperators.lmev(solid, seed, seed, 2, new Vector3Dd(1.0, 0.0, 0.0));
        _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(0);

        // Action
        PolyhedralBoundedSolidEulerOperators.lkev(solid, edge.getRightHalf(), edge.getLeftHalf());

        // Assert
        assertThat(solid.getEdgesList().size()).isZero();
        assertThat(solid.getVerticesList().size()).isEqualTo(1);
        assertThat(solid.getPolygonsList().size()).isEqualTo(1);
        assertThat(solid.findFace(1).getBoundariesList().get(0).getHalfEdgesList().size())
            .isEqualTo(1);
        assertThat(solid.findFace(1).getBoundariesList().get(0)
            .getBoundaryStartHalfEdge().getParentEdge()).isNull();
    }

    @Test
    void given_boxVertexNeighborhood_when_lmevSplitsVertex_then_addsOneEdgeAndOneVertex()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidHalfEdge[] pair =
            firstDistinctHalfEdgesStartingAtSameVertex(solid);
        int faceCount = solid.getPolygonsList().size();
        int edgeCount = solid.getEdgesList().size();
        int vertexCount = solid.getVerticesList().size();
        int newVertexId = solid.getMaxVertexId() + 1;

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(solid, pair[0], pair[1], newVertexId, pair[0].getStartingVertex().getPosition());

        // Assert
        assertThat(solid.getPolygonsList().size()).isEqualTo(faceCount);
        assertThat(solid.getEdgesList().size()).isEqualTo(edgeCount + 1);
        assertThat(solid.getVerticesList().size()).isEqualTo(vertexCount + 1);
        assertThat(solid.findVertex(newVertexId)).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    @Test
    void given_openWire_when_lmefClosesLoop_then_addsOneEdgeAndOneFace()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createThreeEdgeWire();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        _PolyhedralBoundedSolidHalfEdge he1 = face.findHalfEdge(4);
        _PolyhedralBoundedSolidHalfEdge he2 = face.findHalfEdge(1);
        int edgeCount = solid.getEdgesList().size();
        int vertexCount = solid.getVerticesList().size();

        // Action
        _PolyhedralBoundedSolidFace newFace = PolyhedralBoundedSolidEulerOperators.lmef(solid, he1, he2, 2);

        // Assert
        assertThat(newFace).isNotNull();
        assertThat(solid.getPolygonsList().size()).isEqualTo(2);
        assertThat(solid.getEdgesList().size()).isEqualTo(edgeCount + 1);
        assertThat(solid.getVerticesList().size()).isEqualTo(vertexCount);
        assertThat(newFace.getBoundariesList().size()).isEqualTo(1);
        assertThat(newFace.getBoundariesList().get(0).getHalfEdgesList().size())
            .isGreaterThanOrEqualTo(1);
    }

    @Test
    void given_lmefResult_when_lkefKillsCreatedEdge_then_mergesFaces()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createThreeEdgeWire();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        _PolyhedralBoundedSolidFace newFace =
            PolyhedralBoundedSolidEulerOperators.lmef(solid, face.findHalfEdge(4), face.findHalfEdge(1), 2);
        _PolyhedralBoundedSolidEdge edgeToKill =
            newFace.getBoundariesList().get(0).getBoundaryStartHalfEdge().getParentEdge();
        int edgeCount = solid.getEdgesList().size();

        // Action
        PolyhedralBoundedSolidEulerOperators.lkef(solid, edgeToKill.getRightHalf(), edgeToKill.getLeftHalf());

        // Assert
        assertThat(solid.getPolygonsList().size()).isEqualTo(1);
        assertThat(solid.getEdgesList().size()).isEqualTo(edgeCount - 1);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    @Test
    void given_faceWithBridgeEdge_when_lkemrKillsEdge_then_createsRing()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createPlanarFaceWithBridgeToHoleSeed();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        _PolyhedralBoundedSolidHalfEdge he1 = face.findHalfEdge(1, 5);
        _PolyhedralBoundedSolidHalfEdge he2 = face.findHalfEdge(5, 1);
        int edgeCount = solid.getEdgesList().size();
        int loopCount = face.getBoundariesList().size();

        // Action
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, he1, he2);

        // Assert
        assertThat(solid.getEdgesList().size()).isEqualTo(edgeCount - 1);
        assertThat(face.getBoundariesList().size()).isEqualTo(loopCount + 1);
    }

    @Test
    void given_lkemrResult_when_lmekrConnectsLoops_then_restoresSingleLoop()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createPlanarFaceWithBridgeToHoleSeed();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        _PolyhedralBoundedSolidHalfEdge he1 = face.findHalfEdge(1, 5);
        _PolyhedralBoundedSolidHalfEdge he2 = face.findHalfEdge(5, 1);
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, he1, he2);
        int edgeCount = solid.getEdgesList().size();
        _PolyhedralBoundedSolidLoop outer = face.getBoundariesList().get(0);
        _PolyhedralBoundedSolidLoop ring = face.getBoundariesList().get(1);

        // Action
        PolyhedralBoundedSolidEulerOperators.lmekr(solid, outer.getBoundaryStartHalfEdge(), ring.getBoundaryStartHalfEdge());

        // Assert
        assertThat(solid.getEdgesList().size()).isEqualTo(edgeCount + 1);
        assertThat(face.getBoundariesList().size()).isEqualTo(1);
    }

    /**
    lmekr removes the loop of its second half-edge. When that loop is the
    outer loop of the face (the first half-edge is on a ring), the merged
    loop is the outer boundary and must come first. It used to stay in the
    place of the ring, so that in a face with another ring that other ring
    was taken for the outer loop. The connect stage of the set operations
    does exactly this when a face is crossed by several chords that pass
    through vertices inside the face (plan-stage11 Phase F): every later
    decision about where a pending ring belongs was then taken against the
    wrong loop.
    */
    @Test
    void given_faceWithTwoRings_when_lmekrMergesTheOuterLoopIntoARing_then_mergedLoopIsTheOuterLoop()
    {
        // 1. Arrange
        // A square face with two strut rings, {5,6} and {7,8}.
        PolyhedralBoundedSolid solid = createPlanarFaceWithBridgeToHoleSeed();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        PolyhedralBoundedSolidEulerOperators.lmev(solid,
            solid.findVertex(5).getEmanatingHalfEdge(),
            solid.findVertex(5).getEmanatingHalfEdge(), 6,
            new Vector3Dd(0.4, 0.3, 0.0));
        PolyhedralBoundedSolidEulerOperators.lkemr(solid,
            face.findHalfEdge(1, 5), face.findHalfEdge(5, 1));
        PolyhedralBoundedSolidEulerOperators.lmev(solid,
            face.findHalfEdge(3), face.findHalfEdge(3), 7,
            new Vector3Dd(0.75, 0.75, 0.0));
        PolyhedralBoundedSolidEulerOperators.lmev(solid,
            solid.findVertex(7).getEmanatingHalfEdge(),
            solid.findVertex(7).getEmanatingHalfEdge(), 8,
            new Vector3Dd(0.6, 0.7, 0.0));
        PolyhedralBoundedSolidEulerOperators.lkemr(solid,
            face.findHalfEdge(3, 7), face.findHalfEdge(7, 3));
        assertThat(face.getBoundariesList().size()).isEqualTo(3);
        _PolyhedralBoundedSolidLoop outer = face.getBoundariesList().get(0);
        _PolyhedralBoundedSolidLoop firstRing = loopThrough(face, 5);
        _PolyhedralBoundedSolidLoop secondRing = loopThrough(face, 7);
        assertThat(firstRing).isNotSameAs(outer).isNotSameAs(secondRing);

        // Action
        // The ring half-edge first, the outer half-edge second.
        PolyhedralBoundedSolidEulerOperators.lmekr(solid,
            firstRing.getBoundaryStartHalfEdge(), outer.getBoundaryStartHalfEdge());

        // Assert
        assertThat(face.getBoundariesList().size()).isEqualTo(2);
        assertThat(face.getBoundariesList().get(0)).isSameAs(firstRing);
        assertThat(face.getBoundariesList().get(1)).isSameAs(secondRing);
        assertThat(loopThrough(face, 1)).isSameAs(face.getBoundariesList().get(0));
        assertThat(loopThrough(face, 3)).isSameAs(face.getBoundariesList().get(0));
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    private static _PolyhedralBoundedSolidLoop loopThrough(
        _PolyhedralBoundedSolidFace face, int vertexId)
    {
        int i;
        int j;

        for ( i = 0; i < face.getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            for ( j = 0; j < loop.getHalfEdgesList().size(); j++ ) {
                if ( loop.getHalfEdgesList().get(j).getStartingVertex().getId() ==
                     vertexId ) {
                    return loop;
                }
            }
        }
        return null;
    }

    @Test
    void given_faceWithRing_when_lringmvReordersOuterLoop_then_keepsSameFace()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createPlanarFaceWithBridgeToHoleSeed();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, face.findHalfEdge(1, 5), face.findHalfEdge(5, 1));
        _PolyhedralBoundedSolidLoop ring = face.getBoundariesList().get(1);

        // Action
        boolean movedToOuter = PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, face, true);
        boolean ringBecameOuter = (face.getBoundariesList().get(0) == ring);
        boolean movedBackToInner = PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, face, false);

        // Assert
        assertThat(movedToOuter).isTrue();
        assertThat(ringBecameOuter).isTrue();
        assertThat(movedBackToInner).isTrue();
        assertThat(face.getBoundariesList().get(0)).isNotSameAs(ring);
        assertThat(ring.getParentFace()).isSameAs(face);
    }

    @Test
    void given_faceWithRing_when_lringmvMovesLoopToAnotherFace_then_updatesOwnership()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createPlanarFaceWithBridgeToHoleSeed();
        _PolyhedralBoundedSolidFace sourceFace = solid.findFace(1);
        _PolyhedralBoundedSolidFace targetFace = solid.findFace(2);
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, sourceFace.findHalfEdge(1, 5),
            sourceFace.findHalfEdge(5, 1));
        _PolyhedralBoundedSolidLoop ring = sourceFace.getBoundariesList().get(1);
        int sourceLoopCount = sourceFace.getBoundariesList().size();
        int targetLoopCount = targetFace.getBoundariesList().size();

        // Action
        boolean result = PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, targetFace, false);

        // Assert
        assertThat(result).isTrue();
        assertThat(sourceFace.getBoundariesList().size())
            .isEqualTo(sourceLoopCount - 1);
        assertThat(targetFace.getBoundariesList().size())
            .isEqualTo(targetLoopCount + 1);
        assertThat(ring.getParentFace()).isSameAs(targetFace);
        assertThat(targetFace.getBoundariesList().get(0)).isNotSameAs(ring);
    }

    @Test
    void given_skeletalSolid_when_kvfs_then_clearsSolid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSkeletalSolid();

        // Action
        PolyhedralBoundedSolidEulerOperators.kvfs(solid);

        // Assert
        assertThat(solid.getPolygonsList().size()).isZero();
        assertThat(solid.getEdgesList().size()).isZero();
        assertThat(solid.getVerticesList().size()).isZero();
    }

    @Test
    void given_skeletalSolid_when_smev_then_delegatesToRobustLmev()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSkeletalSolid();

        // Action
        boolean result = PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2, new Vector3Dd(1.0, 0.0, 0.0));

        // Assert
        assertThat(result).isTrue();
        assertThat(solid.getPolygonsList().size()).isEqualTo(1);
        assertThat(solid.getEdgesList().size()).isEqualTo(1);
        assertThat(solid.getVerticesList().size()).isEqualTo(2);
    }

    @Test
    void given_boxVertexNeighborhood_when_mev_then_splitsVertex()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidHalfEdge[] pair =
            firstDistinctHalfEdgesStartingAtSameVertex(solid);
        int vertexCount = solid.getVerticesList().size();
        int edgeCount = solid.getEdgesList().size();
        int newVertexId = solid.getMaxVertexId() + 1;

        // Action
        boolean result = PolyhedralBoundedSolidEulerOperators.mev(solid, 
            pair[0].getParentLoop().getParentFace().getId(),
            pair[1].getParentLoop().getParentFace().getId(),
            pair[0].getStartingVertex().getId(),
            pair[0].next().getStartingVertex().getId(),
            pair[1].next().getStartingVertex().getId(),
            newVertexId,
            pair[0].getStartingVertex().getPosition());

        // Assert
        assertThat(result).isTrue();
        assertThat(solid.getVerticesList().size()).isEqualTo(vertexCount + 1);
        assertThat(solid.getEdgesList().size()).isEqualTo(edgeCount + 1);
        assertThat(solid.findVertex(newVertexId)).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    @Test
    void given_openWire_when_smef_then_closesLoop()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createThreeEdgeWire();

        // Action
        boolean result = PolyhedralBoundedSolidEulerOperators.smef(solid, 1, 4, 1, 2);

        // Assert
        assertThat(result).isTrue();
        assertThat(solid.getPolygonsList().size()).isEqualTo(2);
        assertThat(solid.getEdgesList().size()).isEqualTo(4);
    }

    @Test
    void given_openWire_when_mef_then_closesLoop()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createThreeEdgeWire();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        _PolyhedralBoundedSolidHalfEdge he1 = face.findHalfEdge(4);
        _PolyhedralBoundedSolidHalfEdge he2 = face.findHalfEdge(1);

        // Action
        boolean result = PolyhedralBoundedSolidEulerOperators.mef(solid, 1, 1,
            he1.getStartingVertex().getId(), he1.next().getStartingVertex().getId(),
            he2.getStartingVertex().getId(), he2.next().getStartingVertex().getId(), 2);

        // Assert
        assertThat(result).isTrue();
        assertThat(solid.getPolygonsList().size()).isEqualTo(2);
        assertThat(solid.getEdgesList().size()).isEqualTo(4);
    }

    @Test
    void given_faceWithBridgeEdge_when_kemr_then_createsRing()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createPlanarFaceWithBridgeToHoleSeed();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        int loopCount = face.getBoundariesList().size();

        // Action
        boolean result = PolyhedralBoundedSolidEulerOperators.kemr(solid, 1, 1, 1, 5, 5, 1);

        // Assert
        assertThat(result).isTrue();
        assertThat(face.getBoundariesList().size()).isEqualTo(loopCount + 1);
    }

    @Test
    void given_twoFaces_when_kfmrh_then_secondFaceBecomesInnerLoop()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidFace face1 = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidFace face2 = solid.getPolygonsList().get(1);
        int faceCount = solid.getPolygonsList().size();
        int loopCount = face1.getBoundariesList().size();

        // Action
        boolean result = PolyhedralBoundedSolidEulerOperators.kfmrh(solid, face1.getId(), face2.getId());

        // Assert
        assertThat(result).isTrue();
        assertThat(solid.getPolygonsList().size()).isEqualTo(faceCount - 1);
        assertThat(face1.getBoundariesList().size())
            .isEqualTo(loopCount + face2.getBoundariesList().size());
        assertThat(solid.findFace(face2.getId())).isNull();
    }

    @Test
    void given_boxNeighborhood_when_lmevThenLkev_then_restoresTopologicalIdentity()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        TopologicalSignature before = TopologicalSignature.from(solid);
        _PolyhedralBoundedSolidHalfEdge[] pair =
            firstDistinctHalfEdgesStartingAtSameVertex(solid);
        int newVertexId = solid.getMaxVertexId() + 1;

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(solid, pair[0], pair[1], newVertexId, pair[0].getStartingVertex().getPosition());
        _PolyhedralBoundedSolidHalfEdge newVertexHalfEdge =
            solid.findVertex(newVertexId).getEmanatingHalfEdge();
        PolyhedralBoundedSolidEulerOperators.lkev(solid, newVertexHalfEdge, newVertexHalfEdge.mirrorHalfEdge());

        // Assert
        assertThat(TopologicalSignature.from(solid)).isEqualTo(before);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    @Test
    void given_openWire_when_lmefThenLkef_then_restoresTopologicalIdentity()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createThreeEdgeWire();
        TopologicalSignature before = TopologicalSignature.from(solid);
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        _PolyhedralBoundedSolidFace newFace =
            PolyhedralBoundedSolidEulerOperators.lmef(solid, face.findHalfEdge(4), face.findHalfEdge(1), 2);
        _PolyhedralBoundedSolidEdge edgeToKill =
            newFace.getBoundariesList().get(0).getBoundaryStartHalfEdge().getParentEdge();

        // Action
        PolyhedralBoundedSolidEulerOperators.lkef(solid, edgeToKill.getRightHalf(), edgeToKill.getLeftHalf());

        // Assert
        assertThat(TopologicalSignature.from(solid)).isEqualTo(before);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    @Test
    void given_faceWithBridge_when_lkemrThenLmekr_then_restoresTopologicalIdentity()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createPlanarFaceWithBridgeToHoleSeed();
        TopologicalSignature before = TopologicalSignature.from(solid);
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, face.findHalfEdge(1, 5), face.findHalfEdge(5, 1));
        _PolyhedralBoundedSolidLoop outer = face.getBoundariesList().get(0);
        _PolyhedralBoundedSolidLoop ring = face.getBoundariesList().get(1);

        // Action
        PolyhedralBoundedSolidEulerOperators.lmekr(solid, outer.getBoundaryStartHalfEdge(), ring.getBoundaryStartHalfEdge());

        // Assert
        assertThat(TopologicalSignature.from(solid)).isEqualTo(before);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    @Test
    void given_twoFaces_when_lkfmrhThenLmfkrh_then_restoresTopologicalIdentity()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        TopologicalSignature before = TopologicalSignature.from(solid);
        _PolyhedralBoundedSolidFace face1 = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidFace face2 = solid.getPolygonsList().get(1);
        int newFaceId = solid.getMaxFaceId() + 1;

        // Action
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solid, face1, face2);
        _PolyhedralBoundedSolidLoop loopToPromote =
            face1.getBoundariesList().get(face1.getBoundariesList().size() - 1);
        PolyhedralBoundedSolidEulerOperators.lmfkrh(solid, loopToPromote, newFaceId);

        // Assert
        assertThat(TopologicalSignature.from(solid)).isEqualTo(before);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    @Test
    void given_skeletalSolid_when_twoStrutsThenLmef_then_createsTriangularLaminaTopology()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSkeletalSolid();
        _PolyhedralBoundedSolidHalfEdge seed =
            solid.findFace(1).getBoundariesList().get(0).getBoundaryStartHalfEdge();

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(solid, seed, seed, 2, new Vector3Dd(1.0, 0.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.lmev(solid, solid.findVertex(2).getEmanatingHalfEdge(),
            solid.findVertex(2).getEmanatingHalfEdge(), 3,
            new Vector3Dd(0.0, 1.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.lmef(solid, solid.findFace(1).findHalfEdge(3),
            solid.findFace(1).findHalfEdge(1), 2);

        // Assert
        assertThat(solid.getPolygonsList().size()).isEqualTo(2);
        assertThat(solid.getEdgesList().size()).isEqualTo(3);
        assertThat(solid.getVerticesList().size()).isEqualTo(3);
        assertThat(TopologicalSignature.from(solid).loopHalfEdgeCounts)
            .containsExactly(3, 3);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    private static PolyhedralBoundedSolid createSkeletalSolid()
    {
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(0.0, 0.0, 0.0), 1, 1);
        return solid;
    }

    private static PolyhedralBoundedSolid createThreeEdgeWire()
    {
        PolyhedralBoundedSolid solid = createSkeletalSolid();
        _PolyhedralBoundedSolidHalfEdge he =
            solid.findFace(1).getBoundariesList().get(0).getBoundaryStartHalfEdge();

        PolyhedralBoundedSolidEulerOperators.lmev(solid, he, he, 2, new Vector3Dd(1.0, 0.0, 0.0));
        he = solid.findVertex(2).getEmanatingHalfEdge();
        PolyhedralBoundedSolidEulerOperators.lmev(solid, he, he, 3, new Vector3Dd(1.0, 1.0, 0.0));
        he = solid.findVertex(3).getEmanatingHalfEdge();
        PolyhedralBoundedSolidEulerOperators.lmev(solid, he, he, 4, new Vector3Dd(0.0, 1.0, 0.0));
        return solid;
    }

    private static PolyhedralBoundedSolid createPlanarFaceWithBridgeToHoleSeed()
    {
        PolyhedralBoundedSolid solid = createSkeletalSolid();
        PolyhedralBoundedSolidEulerOperators.lmev(solid, solid.findFace(1).getBoundariesList().get(0).getBoundaryStartHalfEdge(),
            solid.findFace(1).getBoundariesList().get(0).getBoundaryStartHalfEdge(),
            2, new Vector3Dd(1.0, 0.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.lmev(solid, solid.findVertex(2).getEmanatingHalfEdge(),
            solid.findVertex(2).getEmanatingHalfEdge(), 3,
            new Vector3Dd(1.0, 1.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.lmev(solid, solid.findVertex(3).getEmanatingHalfEdge(),
            solid.findVertex(3).getEmanatingHalfEdge(), 4,
            new Vector3Dd(0.0, 1.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.lmef(solid, solid.findFace(1).findHalfEdge(4),
            solid.findFace(1).findHalfEdge(1), 2);
        PolyhedralBoundedSolidEulerOperators.lmev(solid, solid.findFace(1).findHalfEdge(1),
            solid.findFace(1).findHalfEdge(1), 5,
            new Vector3Dd(0.25, 0.25, 0.0));
        return solid;
    }

    private static _PolyhedralBoundedSolidHalfEdge[]
    firstDistinctHalfEdgesStartingAtSameVertex(PolyhedralBoundedSolid solid)
    {
        int i;
        int j;

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidHalfEdge a =
                solid.getPolygonsList().get(i).getBoundariesList().get(0)
                    .getBoundaryStartHalfEdge();
            do {
                for ( j = i; j < solid.getPolygonsList().size(); j++ ) {
                    _PolyhedralBoundedSolidHalfEdge b =
                        solid.getPolygonsList().get(j).getBoundariesList().get(0)
                            .getBoundaryStartHalfEdge();
                    do {
                        if ( a != b && a.getStartingVertex() == b.getStartingVertex() ) {
                            return new _PolyhedralBoundedSolidHalfEdge[] { a, b  };
                        }
                        b = b.next();
                    } while ( b != solid.getPolygonsList().get(j).getBoundariesList().get(0)
                        .getBoundaryStartHalfEdge() );
                }
                a = a.next();
            } while ( a != solid.getPolygonsList().get(i).getBoundariesList().get(0)
                .getBoundaryStartHalfEdge() );
        }
        throw new IllegalStateException("Expected at least one split vertex.");
    }

    private static final class TopologicalSignature
    {
        private final int faceCount;
        private final int edgeCount;
        private final int vertexCount;
        private final ArrayList<Integer> loopsPerFace;
        private final ArrayList<Integer> loopHalfEdgeCounts;

        private TopologicalSignature(PolyhedralBoundedSolid solid)
        {
            int i;
            int j;

            faceCount = solid.getPolygonsList().size();
            edgeCount = solid.getEdgesList().size();
            vertexCount = solid.getVerticesList().size();
            loopsPerFace = new ArrayList<>();
            loopHalfEdgeCounts = new ArrayList<>();

            for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
                _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
                loopsPerFace.add(face.getBoundariesList().size());
                for ( j = 0; j < face.getBoundariesList().size(); j++ ) {
                    loopHalfEdgeCounts.add(
                        face.getBoundariesList().get(j).getHalfEdgesList().size());
                }
            }
            Collections.sort(loopsPerFace);
            Collections.sort(loopHalfEdgeCounts);
        }

        static TopologicalSignature from(PolyhedralBoundedSolid solid)
        {
            return new TopologicalSignature(solid);
        }

        @Override
        public boolean equals(Object other)
        {
            if ( this == other ) {
                return true;
            }
            if ( !(other instanceof TopologicalSignature topologicalSignature) ) {
                return false;
            }
            return faceCount == topologicalSignature.faceCount &&
                edgeCount == topologicalSignature.edgeCount &&
                vertexCount == topologicalSignature.vertexCount &&
                loopsPerFace.equals(topologicalSignature.loopsPerFace) &&
                loopHalfEdgeCounts.equals(topologicalSignature.loopHalfEdgeCounts);
        }

        @Override
        public int hashCode()
        {
            int result;

            result = faceCount;
            result = 31 * result + edgeCount;
            result = 31 * result + vertexCount;
            result = 31 * result + loopsPerFace.hashCode();
            result = 31 * result + loopHalfEdgeCounts.hashCode();
            return result;
        }

        @Override
        public String toString()
        {
            return "TopologicalSignature{" +
                "faces=" + faceCount +
                ", edges=" + edgeCount +
                ", vertices=" + vertexCount +
                ", loopsPerFace=" + loopsPerFace +
                ", loopHalfEdgeCounts=" + loopHalfEdgeCounts +
                '}';
        }
    }
}
