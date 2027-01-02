import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidGeometricValidator } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.js";
import { PolyhedralBoundedSolidNumericPolicy } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { PolyhedralBoundedSolidRepair } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidRepair.js";
import { PolyhedralBoundedSolidTestFixtures } from "./PolyhedralBoundedSolidTestFixtures.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { _PolyhedralBoundedSolidLoop } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { _PolyhedralBoundedSolidTopologicalValidator } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.js";

/**
Solids damaged on purpose: the validators tell what is wrong, the queries on
the nodes answer that there is nothing, and the repair says what it changed.
*/
function createBox(): PolyhedralBoundedSolid {
    return PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
}

function outerLoop(solid: PolyhedralBoundedSolid, face: number): _PolyhedralBoundedSolidLoop {
    return solid.getPolygonsList().get(face)!.getBoundariesList().get(0)!;
}

function createLamina(p0: Vector3Dd, p1: Vector3Dd, p2: Vector3Dd): PolyhedralBoundedSolid {
    const solid = new PolyhedralBoundedSolid();
    PolyhedralBoundedSolidEulerOperators.mvfs(solid, p0, 1, 1);
    PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2, p1);
    PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 2, 3, p2);
    PolyhedralBoundedSolidEulerOperators.smef(solid, 1, 3, 1, 2);
    return solid;
}

function faceWithPlane(solid: PolyhedralBoundedSolid, z: number, normalZ: number): number {
    for (let i = 0; i < solid.getPolygonsList().size(); i++) {
        const face = solid.getPolygonsList().get(i);
        const plane = face!.getContainingPlane();
        const normal = plane!.getNormal();
        const p = face!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
        if (normal.z() * normalZ > 0.5 && Math.abs(p.z() - z) < 1.0e-9) {
            return i;
        }
    }
    return -1;
}

describe("PolyhedralBoundedSolidDamagedTest", () => {
    it("given_anEdgeBetweenTwoSolids_when_validated_then_isRejected", () => {
        // 1. Arrange
        const solid = createBox();
        const other = createBox();
        solid.getEdgesList().get(0)!.setLeftHalf(other.getEdgesList().get(0)!.getLeftHalf());

        // Action
        const valid = _PolyhedralBoundedSolidTopologicalValidator.validateTopologicalIntegrity(solid);

        // Assert
        expect(valid).toBe(false);
    });

    it("given_aLoopWithoutStart_when_validated_then_isRejectedAndNamed", () => {
        // 1. Arrange
        const solid = createBox();
        outerLoop(solid, 2).setBoundaryStartHalfEdge(null);
        const msg = new StringBuilder();

        // Action
        const valid = _PolyhedralBoundedSolidTopologicalValidator.validateTopologicalIntegrity(solid);
        const pointersHold = _PolyhedralBoundedSolidTopologicalValidator.validateBackPointers(solid, msg);

        // Assert
        expect(valid).toBe(false);
        expect(pointersHold).toBe(false);
        expect(msg.toString().includes("has a loop whose start half-edge is not a member of the loop.")).toBe(true);
    });

    it("given_aLoopWhichDoesNotClose_when_validated_then_isRejected", () => {
        // 1. Arrange
        const solid = createBox();
        const face = solid.getPolygonsList().get(0);
        const loop = outerLoop(solid, 0);
        const start = loop.getBoundaryStartHalfEdge();
        loop.getHalfEdgesList().locateWindowAtElem(start!);
        loop.getHalfEdgesList().removeElemAtWindow();

        // Action / Assert
        expect(start!.next()).toBeNull();
        expect(PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(face!)).toBe(false);
        expect(_PolyhedralBoundedSolidTopologicalValidator.validateTopologicalIntegrity(solid)).toBe(false);
        expect(solid.toString().includes("(not closed loop)")).toBe(true);

        // The loop has its half-edge again
        loop.getHalfEdgesList().add(start!);
    });

    it("given_aHalfEdgeWithAnotherParentLoop_when_backPointersChecked_then_theFaceIsNamed", () => {
        // 1. Arrange
        const solid = createBox();
        outerLoop(solid, 0).getHalfEdgesList().get(1)!.setParentLoop(outerLoop(solid, 1));
        const msg = new StringBuilder();

        // Action
        const pointersHold = _PolyhedralBoundedSolidTopologicalValidator.validateBackPointers(solid, msg);

        // Assert
        expect(pointersHold).toBe(false);
        expect(msg.toString().includes("has a half-edge whose parent loop is another loop.")).toBe(true);
    });

    it("given_aVertexWithAWrongHalfEdge_when_repaired_then_itsPointersHoldAgain", () => {
        // 1. Arrange
        const solid = createBox();
        solid.getVerticesList().get(0)!.setEmanatingHalfEdge(solid.getVerticesList().get(1)!.getEmanatingHalfEdge());
        solid.getVerticesList().get(2)!.setEmanatingHalfEdge(null);
        const msg = new StringBuilder();

        // Action
        const pointersHold = _PolyhedralBoundedSolidTopologicalValidator.validateBackPointers(solid, msg);
        const report = PolyhedralBoundedSolidRepair.remakeEmanatingHalfEdgeReferences(solid);
        const pointersHoldAfterRepair = _PolyhedralBoundedSolidTopologicalValidator.validateBackPointers(solid, msg);

        // Assert
        expect(pointersHold).toBe(false);
        expect(msg.toString().includes("emanating half-edge starts at another vertex.")).toBe(true);
        expect(pointersHoldAfterRepair).toBe(true);
        expect(report.isClean()).toBe(false);
        expect(report.getRemovedVertices()).toBe(0);
        expect(report.toString()).toBe("Report{relinkedVertices=2, removedVertices=0}");
    });

    it("given_repeatedAndTooLargeIds_when_checked_then_eachOneIsNamed", () => {
        // 1. Arrange
        const repeated = createBox();
        const tooLarge = createBox();
        const healthy = createBox();
        repeated.getPolygonsList().get(3)!.setId(repeated.getPolygonsList().get(1)!.getId());
        repeated.getVerticesList().get(5)!.setId(repeated.getVerticesList().get(4)!.getId());
        tooLarge.setMaxFaceId(5);
        tooLarge.setMaxVertexId(7);
        const msg = new StringBuilder();

        // Action
        const repeatedUnique = PolyhedralBoundedSolidGeometricValidator.validateUniqueFaceAndVertexIds(repeated, msg);
        const tooLargeUnique = PolyhedralBoundedSolidGeometricValidator.validateUniqueFaceAndVertexIds(tooLarge, msg);
        const operands = PolyhedralBoundedSolidValidationEngine.validateBooleanInputs(healthy, repeated, msg);

        // Assert
        expect(repeatedUnique).toBe(false);
        expect(tooLargeUnique).toBe(false);
        expect(operands).toBe(false);
        expect(msg.toString().includes("duplicate face id=2")).toBe(true);
        expect(msg.toString().includes("duplicate vertex id=5")).toBe(true);
        expect(msg.toString().includes("face id 6 exceeds maxFaceId=5")).toBe(true);
        expect(msg.toString().includes("vertex id 8 exceeds maxVertexId=7")).toBe(true);
        expect(msg.toString().includes("solidB has ID violations")).toBe(true);
    });

    it("given_aSecondOperandWithABrokenEdge_when_validated_then_itIsNamed", () => {
        // 1. Arrange
        const healthy = createBox();
        const broken = createBox();
        broken.getEdgesList().get(0)!.setLeftHalf(null);
        const msg = new StringBuilder();

        // Action
        const operands = PolyhedralBoundedSolidValidationEngine.validateBooleanInputs(healthy, broken, msg);

        // Assert
        expect(operands).toBe(false);
        expect(msg.toString().includes("solidB failed validateIntermediate")).toBe(true);
        expect(msg.toString().includes("solidA")).toBe(false);
    });

    it("given_differentSolids_when_compared_then_areNotIdentical", () => {
        // 1. Arrange
        const box = createBox();
        const sameBox = createBox();
        const largerBox = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 2.0, 0.0, 0.0, 0.0);
        const splitBox = createBox();
        const start = outerLoop(splitBox, 0).getBoundaryStartHalfEdge();
        PolyhedralBoundedSolidEulerOperators.smef(
            splitBox,
            splitBox.getPolygonsList().get(0)!.getId(),
            start!.getStartingVertex().getId(),
            start!.next()!.next()!.getStartingVertex().getId(),
            7,
        );

        // Action / Assert
        expect(PolyhedralBoundedSolidValidationEngine.areGeometricallyIdentical(box, sameBox, 1.0e-9)).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.areGeometricallyIdentical(box, null, 1.0e-9)).toBe(false);
        expect(PolyhedralBoundedSolidValidationEngine.areGeometricallyIdentical(box, largerBox, 1.0e-9)).toBe(false);
        expect(PolyhedralBoundedSolidValidationEngine.areGeometricallyIdentical(box, splitBox, 1.0e-9)).toBe(false);
    });

    it("given_boxesWhichTouchWithoutSharingEdges_when_facesChecked_then_theIntersectionIsImproper", () => {
        // 1. Arrange
        // A small box on the middle of a face, before and after the large one, and
        // two bars which cross with a face of each one on the same plane
        const largeThenSmall = createBox();
        const small1 = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75);
        largeThenSmall.merge(small1);
        const smallThenLarge = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75);
        const large = createBox();
        smallThenLarge.merge(large);
        const bars = PolyhedralBoundedSolidTestFixtures.createBoxSolid(3.0, 0.5, 1.0, 0.0, 0.0, 0.0);
        const secondBar = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 3.0, 1.0, 0.0, 0.0, 1.0);
        bars.merge(secondBar);
        const apart = createBox();
        const farAway = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 4.0, 0.0, 0.0);
        apart.merge(farAway);
        const msg = new StringBuilder();

        // Action / Assert
        expect(PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(apart, msg)).toBe(true);
        expect(PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(largeThenSmall, msg)).toBe(
            false,
        );
        expect(PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(smallThenLarge, msg)).toBe(
            false,
        );
        expect(PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(bars, msg)).toBe(false);
    });

    it("given_aRingWhichCrossesTheOuterLoop_when_loopsChecked_then_isRejected", () => {
        // 1. Arrange
        // A small box over the edge of the upper face, and one inside it
        const crossing = createBox();
        const onTheEdge = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.5, 0.0, 0.75);
        crossing.merge(onTheEdge);
        const inside = createBox();
        const onTheMiddle = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75);
        inside.merge(onTheMiddle);
        const msg = new StringBuilder();

        // Action
        PolyhedralBoundedSolidEulerOperators.lkfmrh(
            crossing,
            crossing.getPolygonsList().get(faceWithPlane(crossing, 0.5, 1.0)),
            crossing.getPolygonsList().get(faceWithPlane(crossing, 0.5, -1.0)),
        );
        PolyhedralBoundedSolidEulerOperators.lkfmrh(
            inside,
            inside.getPolygonsList().get(faceWithPlane(inside, 0.5, 1.0)),
            inside.getPolygonsList().get(faceWithPlane(inside, 0.5, -1.0)),
        );

        // Assert
        expect(PolyhedralBoundedSolidGeometricValidator.validateLoopsStrict(inside, msg)).toBe(true);
        expect(PolyhedralBoundedSolidGeometricValidator.validateLoopsStrict(crossing, msg)).toBe(false);
        expect(msg.toString().includes("has intersecting loops.")).toBe(true);
    });

    it("given_laminae_when_validated_then_onlyTheOneWithAreaIsAccepted", () => {
        // 1. Arrange
        const triangle = createLamina(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0));
        const sliver = createLamina(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1.0e-14, 0));
        const line = createLamina(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(2, 0, 0));
        const context = PolyhedralBoundedSolidNumericPolicy.fromScale(1.0);
        const msg = new StringBuilder();

        // Action / Assert
        expect(PolyhedralBoundedSolidGeometricValidator.validateNoCollapsedLaminae(triangle, context, msg)).toBe(true);
        expect(PolyhedralBoundedSolidGeometricValidator.validateNoCollapsedLaminae(sliver, context, msg)).toBe(false);
        expect(msg.toString().includes("is collapsed: area")).toBe(true);
        expect(PolyhedralBoundedSolidGeometricValidator.validateLoopsStrict(line, msg)).toBe(false);
        expect(msg.toString().includes("has no containing plane for strict checks.")).toBe(true);
    });

    it("given_faces_when_theirOrientationsAreCompared_then_onlyTheOpposedOnesAreRejected", () => {
        // 1. Arrange
        // The normals of the two sides of a lamina are opposite
        const box = createBox();
        const lamina = createLamina(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0));
        const empty = new PolyhedralBoundedSolid();
        const msg = new StringBuilder();

        // Action / Assert
        expect(PolyhedralBoundedSolidGeometricValidator.validateConsistentFaceOrientations(box, msg)).toBe(true);
        expect(PolyhedralBoundedSolidGeometricValidator.validateConsistentFaceOrientations(empty, msg)).toBe(true);
        expect(PolyhedralBoundedSolidGeometricValidator.validateConsistentFaceOrientations(lamina, msg)).toBe(false);
        expect(msg.toString().includes("is opposed to all 3 neighbours (worst cos=-1.000)")).toBe(true);
    });

    it("given_pointsOnOnePlane_when_checked_then_onlyRepeatedPointsAreRejected", () => {
        // 1. Arrange
        const box = createBox();
        const square = new ArrayList<Vector3Dd>();
        square.add(new Vector3Dd(0, 0, 1));
        square.add(new Vector3Dd(1, 0, 1));
        square.add(new Vector3Dd(1, 1, 1));
        square.add(new Vector3Dd(0, 1, 1));
        const repeated = new ArrayList<Vector3Dd>();
        repeated.add(new Vector3Dd(0, 0, 1));
        repeated.add(new Vector3Dd(0, 0, 1));
        repeated.add(new Vector3Dd(0, 0, 1));
        const msg = new StringBuilder();

        // Action / Assert
        expect(PolyhedralBoundedSolidGeometricValidator.validateFacePointsAreCoplanar(square.toArray())).toBe(true);
        expect(PolyhedralBoundedSolidGeometricValidator.validateFacePointsAreCoplanar(repeated.toArray())).toBe(false);
        expect(PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(box, msg)).toBe(true);

        // Action
        outerLoop(box, 0)
            .getBoundaryStartHalfEdge()!
            .getStartingVertex()
            .setPosition(new Vector3Dd(3, 5, 7));

        // Assert
        expect(PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(box, msg)).toBe(false);
    });

    it("given_nodes_when_described_then_theTextNamesTheirNeighbours", () => {
        // 1. Arrange
        const solid = createBox();
        const edge = solid.getEdgesList().get(0);
        const right = edge!.getRightHalf();
        const left = edge!.getLeftHalf();
        const start = String(right!.getStartingVertex().getId());
        const end = String(left!.getStartingVertex().getId());
        const rightText =
            "HalfEdge id " +
            String(right!.getId()) +
            ". From vertex [" +
            start +
            "] to vertex [" +
            end +
            "]. Parent face [" +
            String(right!.getParentLoop().getParentFace().getId()) +
            "]. ";
        const next = ". Next halfedge: " + String(right!.next()!.getId()) + ".";
        const edgeName = "Parent edge " + String(edge!.getId()) + " ";

        // Action / Assert
        expect(edge!.getStartingVertexId()).toBe(right!.getStartingVertex().getId());
        expect(edge!.getEndingVertexId()).toBe(left!.getStartingVertex().getId());
        expect(right!.toString()).toBe(rightText + edgeName + "(right)" + next);
        expect(left!.toString().includes(edgeName + "(left)")).toBe(true);
        expect(right!.getParentLoop().toString()).toBe(
            "Loop, parent face " + String(right!.getParentLoop().getParentFace().getId()),
        );

        // Action
        edge!.setRightHalf(null);
        const inconsistent = right!.toString();
        right!.setParentEdge(null);
        const withoutEdge = right!.toString();
        right!.getStartingVertex().setEmanatingHalfEdge(null);

        // Assert
        expect(inconsistent).toBe(rightText + edgeName + "(INCONSISTENT!)" + next);
        expect(withoutEdge).toBe(rightText + "<without parent edge>" + next);
        expect(right!.getStartingVertex().toString().includes("No associated half-edge.")).toBe(true);
        expect(edge!.getStartingVertexId()).toBe(-1);
        expect(edge!.toString().includes(" / Half2: null. ")).toBe(true);
        edge!.setLeftHalf(null);
        expect(edge!.getEndingVertexId()).toBe(-1);
        expect(edge!.toString().includes("Half1: null. ")).toBe(true);
    });

    it("given_nodesWhichAreMissing_when_asked_then_thereIsNoAnswer", () => {
        // 1. Arrange
        const solid = createBox();
        const loop = outerLoop(solid, 1);

        // Action
        loop.setBoundaryStartHalfEdge(null);

        // Assert
        expect(solid.findVertex(999)).toBeNull();
        expect(solid.findFace(999)).toBeNull();
        expect(solid.toString().includes("<Loop without starting half-edge!>")).toBe(true);
    });
});
