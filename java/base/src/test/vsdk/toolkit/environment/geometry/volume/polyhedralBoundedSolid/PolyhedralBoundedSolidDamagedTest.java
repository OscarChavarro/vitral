package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

import static org.assertj.core.api.Assertions.assertThat;

/**
Solids damaged on purpose: the validators tell what is wrong, the queries on
the nodes answer that there is nothing, and the repair says what it changed.
*/
class PolyhedralBoundedSolidDamagedTest
{
    private static PolyhedralBoundedSolid createBox()
    {
        return PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
    }

    private static _PolyhedralBoundedSolidLoop outerLoop(PolyhedralBoundedSolid solid, int face)
    {
        return solid.getPolygonsList().get(face).getBoundariesList().get(0);
    }

    private static PolyhedralBoundedSolid createLamina(Vector3Dd p0, Vector3Dd p1, Vector3Dd p2)
    {
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, p0, 1, 1);
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2, p1);
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 2, 3, p2);
        PolyhedralBoundedSolidEulerOperators.smef(solid, 1, 3, 1, 2);
        return solid;
    }

    private static int faceWithPlane(PolyhedralBoundedSolid solid, double z, double normalZ)
    {
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            InfinitePlane plane = face.getContainingPlane();
            Vector3Dd normal = plane.getNormal();
            Vector3Dd p = face.getBoundariesList().get(0).getBoundaryStartHalfEdge().getStartingVertex().getPosition();
            if ( normal.z() * normalZ > 0.5 && Math.abs(p.z() - z) < 1.0e-9 ) {
                return i;
            }
        }
        return -1;
    }

    @Test
    void given_anEdgeBetweenTwoSolids_when_validated_then_isRejected()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        PolyhedralBoundedSolid other = createBox();
        solid.getEdgesList().get(0).setLeftHalf(other.getEdgesList().get(0).getLeftHalf());

        // Action
        boolean valid = _PolyhedralBoundedSolidTopologicalValidator.validateTopologicalIntegrity(solid);

        // Assert
        assertThat(valid).isFalse();
    }

    @Test
    void given_aLoopWithoutStart_when_validated_then_isRejectedAndNamed()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        outerLoop(solid, 2).setBoundaryStartHalfEdge(null);
        StringBuilder msg = new StringBuilder();

        // Action
        boolean valid = _PolyhedralBoundedSolidTopologicalValidator.validateTopologicalIntegrity(solid);
        boolean pointersHold = _PolyhedralBoundedSolidTopologicalValidator.validateBackPointers(solid, msg);

        // Assert
        assertThat(valid).isFalse();
        assertThat(pointersHold).isFalse();
        assertThat(msg.toString().contains("has a loop whose start half-edge is not a member of the loop.")).isTrue();
    }

    @Test
    void given_aLoopWhichDoesNotClose_when_validated_then_isRejected()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidLoop loop = outerLoop(solid, 0);
        _PolyhedralBoundedSolidHalfEdge start = loop.getBoundaryStartHalfEdge();
        loop.getHalfEdgesList().locateWindowAtElem(start);
        loop.getHalfEdgesList().removeElemAtWindow();

        // Action / Assert
        assertThat(start.next()).isNull();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(face)).isFalse();
        assertThat(_PolyhedralBoundedSolidTopologicalValidator.validateTopologicalIntegrity(solid)).isFalse();
        assertThat(solid.toString().contains("(not closed loop)")).isTrue();

        // The loop has its half-edge again
        loop.getHalfEdgesList().add(start);
    }

    @Test
    void given_aHalfEdgeWithAnotherParentLoop_when_backPointersChecked_then_theFaceIsNamed()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        outerLoop(solid, 0).getHalfEdgesList().get(1).setParentLoop(outerLoop(solid, 1));
        StringBuilder msg = new StringBuilder();

        // Action
        boolean pointersHold = _PolyhedralBoundedSolidTopologicalValidator.validateBackPointers(solid, msg);

        // Assert
        assertThat(pointersHold).isFalse();
        assertThat(msg.toString().contains("has a half-edge whose parent loop is another loop.")).isTrue();
    }

    @Test
    void given_aVertexWithAWrongHalfEdge_when_repaired_then_itsPointersHoldAgain()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        solid.getVerticesList().get(0).setEmanatingHalfEdge(solid.getVerticesList().get(1).getEmanatingHalfEdge());
        solid.getVerticesList().get(2).setEmanatingHalfEdge(null);
        StringBuilder msg = new StringBuilder();

        // Action
        boolean pointersHold = _PolyhedralBoundedSolidTopologicalValidator.validateBackPointers(solid, msg);
        PolyhedralBoundedSolidRepair.Report report =
            PolyhedralBoundedSolidRepair.remakeEmanatingHalfEdgeReferences(solid);
        boolean pointersHoldAfterRepair =
            _PolyhedralBoundedSolidTopologicalValidator.validateBackPointers(solid, msg);

        // Assert
        assertThat(pointersHold).isFalse();
        assertThat(msg.toString().contains("emanating half-edge starts at another vertex.")).isTrue();
        assertThat(pointersHoldAfterRepair).isTrue();
        assertThat(report.isClean()).isFalse();
        assertThat(report.getRemovedVertices()).isEqualTo(0);
        assertThat(report.toString()).isEqualTo("Report{relinkedVertices=2, removedVertices=0}");
    }

    @Test
    void given_repeatedAndTooLargeIds_when_checked_then_eachOneIsNamed()
    {
        // 1. Arrange
        PolyhedralBoundedSolid repeated = createBox();
        PolyhedralBoundedSolid tooLarge = createBox();
        PolyhedralBoundedSolid healthy = createBox();
        repeated.getPolygonsList().get(3).setId(repeated.getPolygonsList().get(1).getId());
        repeated.getVerticesList().get(5).setId(repeated.getVerticesList().get(4).getId());
        tooLarge.setMaxFaceId(5);
        tooLarge.setMaxVertexId(7);
        StringBuilder msg = new StringBuilder();

        // Action
        boolean repeatedUnique =
            PolyhedralBoundedSolidGeometricValidator.validateUniqueFaceAndVertexIds(repeated, msg);
        boolean tooLargeUnique =
            PolyhedralBoundedSolidGeometricValidator.validateUniqueFaceAndVertexIds(tooLarge, msg);
        boolean operands =
            PolyhedralBoundedSolidValidationEngine.validateBooleanInputs(healthy, repeated, msg);

        // Assert
        assertThat(repeatedUnique).isFalse();
        assertThat(tooLargeUnique).isFalse();
        assertThat(operands).isFalse();
        assertThat(msg.toString().contains("duplicate face id=2")).isTrue();
        assertThat(msg.toString().contains("duplicate vertex id=5")).isTrue();
        assertThat(msg.toString().contains("face id 6 exceeds maxFaceId=5")).isTrue();
        assertThat(msg.toString().contains("vertex id 8 exceeds maxVertexId=7")).isTrue();
        assertThat(msg.toString().contains("solidB has ID violations")).isTrue();
    }

    @Test
    void given_aSecondOperandWithABrokenEdge_when_validated_then_itIsNamed()
    {
        // 1. Arrange
        PolyhedralBoundedSolid healthy = createBox();
        PolyhedralBoundedSolid broken = createBox();
        broken.getEdgesList().get(0).setLeftHalf(null);
        StringBuilder msg = new StringBuilder();

        // Action
        boolean operands =
            PolyhedralBoundedSolidValidationEngine.validateBooleanInputs(healthy, broken, msg);

        // Assert
        assertThat(operands).isFalse();
        assertThat(msg.toString().contains("solidB failed validateIntermediate")).isTrue();
        assertThat(msg.toString().contains("solidA")).isFalse();
    }

    @Test
    void given_differentSolids_when_compared_then_areNotIdentical()
    {
        // 1. Arrange
        PolyhedralBoundedSolid box = createBox();
        PolyhedralBoundedSolid sameBox = createBox();
        PolyhedralBoundedSolid largerBox = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 2.0, 0.0, 0.0, 0.0);
        PolyhedralBoundedSolid splitBox = createBox();
        _PolyhedralBoundedSolidHalfEdge start = outerLoop(splitBox, 0).getBoundaryStartHalfEdge();
        PolyhedralBoundedSolidEulerOperators.smef(splitBox, splitBox.getPolygonsList().get(0).getId(),
            start.getStartingVertex().getId(), start.next().next().getStartingVertex().getId(), 7);

        // Action / Assert
        assertThat(PolyhedralBoundedSolidValidationEngine.areGeometricallyIdentical(
            box, sameBox, 1.0e-9)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine.areGeometricallyIdentical(
            box, null, 1.0e-9)).isFalse();
        assertThat(PolyhedralBoundedSolidValidationEngine.areGeometricallyIdentical(
            box, largerBox, 1.0e-9)).isFalse();
        assertThat(PolyhedralBoundedSolidValidationEngine.areGeometricallyIdentical(
            box, splitBox, 1.0e-9)).isFalse();
    }

    @Test
    void given_boxesWhichTouchWithoutSharingEdges_when_facesChecked_then_theIntersectionIsImproper()
    {
        // 1. Arrange
        // A small box on the middle of a face, before and after the large one, and
        // two bars which cross with a face of each one on the same plane
        PolyhedralBoundedSolid largeThenSmall = createBox();
        PolyhedralBoundedSolid small1 = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75);
        largeThenSmall.merge(small1);
        PolyhedralBoundedSolid smallThenLarge = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75);
        PolyhedralBoundedSolid large = createBox();
        smallThenLarge.merge(large);
        PolyhedralBoundedSolid bars = PolyhedralBoundedSolidTestFixtures.createBoxSolid(3.0, 0.5, 1.0, 0.0, 0.0, 0.0);
        PolyhedralBoundedSolid secondBar = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 3.0, 1.0, 0.0, 0.0, 1.0);
        bars.merge(secondBar);
        PolyhedralBoundedSolid apart = createBox();
        PolyhedralBoundedSolid farAway = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 4.0, 0.0, 0.0);
        apart.merge(farAway);
        StringBuilder msg = new StringBuilder();

        // Action / Assert
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(apart, msg)).isTrue();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(
            largeThenSmall, msg)).isFalse();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(
            smallThenLarge, msg)).isFalse();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(bars, msg)).isFalse();
    }

    @Test
    void given_aRingWhichCrossesTheOuterLoop_when_loopsChecked_then_isRejected()
    {
        // 1. Arrange
        // A small box over the edge of the upper face, and one inside it
        PolyhedralBoundedSolid crossing = createBox();
        PolyhedralBoundedSolid onTheEdge = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.5, 0.0, 0.75);
        crossing.merge(onTheEdge);
        PolyhedralBoundedSolid inside = createBox();
        PolyhedralBoundedSolid onTheMiddle = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75);
        inside.merge(onTheMiddle);
        StringBuilder msg = new StringBuilder();

        // Action
        PolyhedralBoundedSolidEulerOperators.lkfmrh(crossing,
            crossing.getPolygonsList().get(faceWithPlane(crossing, 0.5, 1.0)),
            crossing.getPolygonsList().get(faceWithPlane(crossing, 0.5, -1.0)));
        PolyhedralBoundedSolidEulerOperators.lkfmrh(inside,
            inside.getPolygonsList().get(faceWithPlane(inside, 0.5, 1.0)),
            inside.getPolygonsList().get(faceWithPlane(inside, 0.5, -1.0)));

        // Assert
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateLoopsStrict(inside, msg)).isTrue();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateLoopsStrict(crossing, msg)).isFalse();
        assertThat(msg.toString().contains("has intersecting loops.")).isTrue();
    }

    @Test
    void given_laminae_when_validated_then_onlyTheOneWithAreaIsAccepted()
    {
        // 1. Arrange
        PolyhedralBoundedSolid triangle = createLamina(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0));
        PolyhedralBoundedSolid sliver = createLamina(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1.0e-14, 0));
        PolyhedralBoundedSolid line = createLamina(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(2, 0, 0));
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext context =
            PolyhedralBoundedSolidNumericPolicy.fromScale(1.0);
        StringBuilder msg = new StringBuilder();

        // Action / Assert
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateNoCollapsedLaminae(
            triangle, context, msg)).isTrue();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateNoCollapsedLaminae(
            sliver, context, msg)).isFalse();
        assertThat(msg.toString().contains("is collapsed: area")).isTrue();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateLoopsStrict(line, msg)).isFalse();
        assertThat(msg.toString().contains("has no containing plane for strict checks.")).isTrue();
    }

    @Test
    void given_faces_when_theirOrientationsAreCompared_then_onlyTheOpposedOnesAreRejected()
    {
        // 1. Arrange
        // The normals of the two sides of a lamina are opposite
        PolyhedralBoundedSolid box = createBox();
        PolyhedralBoundedSolid lamina = createLamina(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0));
        PolyhedralBoundedSolid empty = new PolyhedralBoundedSolid();
        StringBuilder msg = new StringBuilder();

        // Action / Assert
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateConsistentFaceOrientations(box, msg)).isTrue();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateConsistentFaceOrientations(empty, msg)).isTrue();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateConsistentFaceOrientations(
            lamina, msg)).isFalse();
        assertThat(msg.toString().contains("is opposed to all 3 neighbours (worst cos=-1.000)")).isTrue();
    }

    @Test
    void given_pointsOnOnePlane_when_checked_then_onlyRepeatedPointsAreRejected()
    {
        // 1. Arrange
        PolyhedralBoundedSolid box = createBox();
        ArrayList<Vector3Dd> square = new ArrayList<Vector3Dd>();
        square.add(new Vector3Dd(0, 0, 1));
        square.add(new Vector3Dd(1, 0, 1));
        square.add(new Vector3Dd(1, 1, 1));
        square.add(new Vector3Dd(0, 1, 1));
        ArrayList<Vector3Dd> repeated = new ArrayList<Vector3Dd>();
        repeated.add(new Vector3Dd(0, 0, 1));
        repeated.add(new Vector3Dd(0, 0, 1));
        repeated.add(new Vector3Dd(0, 0, 1));
        StringBuilder msg = new StringBuilder();

        // Action / Assert
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateFacePointsAreCoplanar(square)).isTrue();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateFacePointsAreCoplanar(repeated)).isFalse();
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(box, msg)).isTrue();

        // Action
        outerLoop(box, 0).getBoundaryStartHalfEdge().getStartingVertex().setPosition(new Vector3Dd(3, 5, 7));

        // Assert
        assertThat(PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(box, msg)).isFalse();
    }

    @Test
    void given_nodes_when_described_then_theTextNamesTheirNeighbours()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(0);
        _PolyhedralBoundedSolidHalfEdge right = edge.getRightHalf();
        _PolyhedralBoundedSolidHalfEdge left = edge.getLeftHalf();
        String start = String.valueOf(right.getStartingVertex().getId());
        String end = String.valueOf(left.getStartingVertex().getId());
        String rightText = ("HalfEdge id ") + String.valueOf(right.getId()) +
            ". From vertex [" + start + "] to vertex [" + end + "]. Parent face [" +
            String.valueOf(right.getParentLoop().getParentFace().getId()) + "]. ";
        String next = (". Next halfedge: ") + String.valueOf(right.next().getId()) + ".";
        String edgeName = ("Parent edge ") + String.valueOf(edge.getId()) + " ";

        // Action / Assert
        assertThat(edge.getStartingVertexId()).isEqualTo(right.getStartingVertex().getId());
        assertThat(edge.getEndingVertexId()).isEqualTo(left.getStartingVertex().getId());
        assertThat(right.toString()).isEqualTo((rightText + edgeName + "(right)" + next));
        assertThat(left.toString().contains(edgeName + "(left)")).isTrue();
        assertThat(right.getParentLoop().toString()).isEqualTo((("Loop, parent face ") +
            String.valueOf(right.getParentLoop().getParentFace().getId())));

        // Action
        edge.setRightHalf(null);
        String inconsistent = right.toString();
        right.setParentEdge(null);
        String withoutEdge = right.toString();
        right.getStartingVertex().setEmanatingHalfEdge(null);

        // Assert
        assertThat(inconsistent).isEqualTo((rightText + edgeName + "(INCONSISTENT!)" + next));
        assertThat(withoutEdge).isEqualTo((rightText + "<without parent edge>" + next));
        assertThat(right.getStartingVertex().toString().contains("No associated half-edge.")).isTrue();
        assertThat(edge.getStartingVertexId()).isEqualTo(-1);
        assertThat(edge.toString().contains(" / Half2: null. ")).isTrue();
        edge.setLeftHalf(null);
        assertThat(edge.getEndingVertexId()).isEqualTo(-1);
        assertThat(edge.toString().contains("Half1: null. ")).isTrue();
    }

    @Test
    void given_nodesWhichAreMissing_when_asked_then_thereIsNoAnswer()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createBox();
        _PolyhedralBoundedSolidLoop loop = outerLoop(solid, 1);

        // Action
        loop.setBoundaryStartHalfEdge(null);

        // Assert
        assertThat(solid.findVertex(999)).isNull();
        assertThat(solid.findFace(999)).isNull();
        assertThat(solid.toString().contains("<Loop without starting half-edge!>")).isTrue();
    }
}
