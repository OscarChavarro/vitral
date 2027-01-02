import { describe, expect, it } from "vitest";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidTestFixtures } from "./PolyhedralBoundedSolidTestFixtures.js";
import { PolyhedralBoundedSolidTopologyEditing } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidLoop } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { _PolyhedralBoundedSolidTopologicalValidator } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.js";

/**
Euler operators and `loopGlue` with arguments they can not use, and the
coincident loops that `maximizeFaces` glues.
*/
function createBox(): PolyhedralBoundedSolid {
    return PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
}

function outerLoop(solid: PolyhedralBoundedSolid, face: number): _PolyhedralBoundedSolidLoop {
    return solid.getPolygonsList().get(face)!.getBoundariesList().get(0)!;
}

function expectBox(solid: PolyhedralBoundedSolid): void {
    expect(solid.getVerticesList().size()).toBe(8);
    expect(solid.getEdgesList().size()).toBe(12);
    expect(solid.getPolygonsList().size()).toBe(6);
    expect(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).toBe(true);
}

function faceWithPlane(
    solid: PolyhedralBoundedSolid,
    z: number,
    normalZ: number,
    skipped: number,
): _PolyhedralBoundedSolidFace | null {
    let left = skipped;
    for (let i = 0; i < solid.getPolygonsList().size(); i++) {
        const face = solid.getPolygonsList().get(i);
        const plane = face!.getContainingPlane();
        const normal = plane!.getNormal();
        const p = face!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
        if (normal.z() * normalZ > 0.5 && Math.abs(p.z() - z) < 1.0e-9) {
            if (left === 0) {
                return face!;
            }
            left--;
        }
    }
    return null;
}

// A ring with one vertex, on the given place of the face
function addVertexRing(
    solid: PolyhedralBoundedSolid,
    face: _PolyhedralBoundedSolidFace,
    vertexId: number,
    position: Vector3Dd,
): void {
    const start = outerLoop(solid, 0).getBoundaryStartHalfEdge()!.getStartingVertex().getId();
    PolyhedralBoundedSolidEulerOperators.smev(solid, face.getId(), start, vertexId, position);
    PolyhedralBoundedSolidEulerOperators.kemr(solid, face.getId(), face.getId(), start, vertexId, vertexId, start);
}

describe("PolyhedralBoundedSolidLoopOperatorsTest", () => {
    it("given_loopsWhichCanNotMove_when_lringmv_then_isRejected", () => {
        // 1. Arrange
        const solid = createBox();
        const other = createBox();
        const face = solid.getPolygonsList().get(0);
        const face2 = solid.getPolygonsList().get(1);
        const loop = outerLoop(solid, 0);

        // Action / Assert
        expect(PolyhedralBoundedSolidEulerOperators.lringmv(solid, null, face, true)).toBe(false);
        expect(PolyhedralBoundedSolidEulerOperators.lringmv(solid, loop, null, true)).toBe(false);
        expect(PolyhedralBoundedSolidEulerOperators.lringmv(solid, loop, other.getPolygonsList().get(0), true)).toBe(
            false,
        );
        expect(PolyhedralBoundedSolidEulerOperators.lringmv(solid, loop, face, false)).toBe(false);
        expect(PolyhedralBoundedSolidEulerOperators.lringmv(solid, loop, face2, false)).toBe(false);
        expectBox(solid);
    });

    it("given_aRing_when_lringmv_then_itsPlaceInTheFaceChanges", () => {
        // 1. Arrange
        const solid = createBox();
        const face = solid.getPolygonsList().get(0);
        const start = outerLoop(solid, 0).getBoundaryStartHalfEdge();
        const center = start!
            .getStartingVertex()
            .getPosition()
            .add(start!.next()!.next()!.getStartingVertex().getPosition())
            .multiply(0.5);
        addVertexRing(solid, face!, 100, center);
        const outer = face!.getBoundariesList().get(0);
        const ring = face!.getBoundariesList().get(1);

        // Action / Assert
        expect(PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, face, false)).toBe(true);
        expect(face!.getBoundariesList().get(0)).toBe(outer);
        expect(PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, face, true)).toBe(true);
        expect(face!.getBoundariesList().get(0)).toBe(ring);
        expect(face!.getBoundariesList().size()).toBe(2);
    });

    it("given_aSolidWhichIsNotASkeleton_when_kvfs_then_itFails", () => {
        // 1. Arrange
        const box = createBox();
        const edge = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(edge, new Vector3Dd(0, 0, 0), 1, 1);
        PolyhedralBoundedSolidEulerOperators.smev(edge, 1, 1, 2, new Vector3Dd(1, 0, 0));

        // Action / Assert
        expect(() => PolyhedralBoundedSolidEulerOperators.kvfs(box)).toThrow(VSDKFatalException);
        expect(() => PolyhedralBoundedSolidEulerOperators.kvfs(edge)).toThrow(VSDKFatalException);
        expectBox(box);
        expect(edge.getEdgesList().size()).toBe(1);
    });

    it("given_halfEdgesOfOtherPlaces_when_joined_then_theSolidStaysAsItWas", () => {
        // 1. Arrange
        const solid = createBox();
        const first = outerLoop(solid, 0).getBoundaryStartHalfEdge();
        const other = outerLoop(solid, 1).getBoundaryStartHalfEdge();

        // Action / Assert
        expect(() =>
            PolyhedralBoundedSolidEulerOperators.lmev(solid, first, first!.next(), 100, new Vector3Dd(0, 0, 0)),
        ).toThrow(VSDKFatalException);
        PolyhedralBoundedSolidEulerOperators.lmekr(solid, first!, first!.next()!);
        PolyhedralBoundedSolidEulerOperators.lmekr(solid, first!, other!);
        expectBox(solid);
    });

    it("given_halfEdgesWithoutLoopOrVertex_when_lmef_then_thereIsNoNewFace", () => {
        // 1. Arrange
        const solid = createBox();
        const loop = outerLoop(solid, 0);
        const first = loop.getBoundaryStartHalfEdge();
        const opposite = first!.next()!.next();
        const vertex = first!.getStartingVertex();

        // Action / Assert
        first!.setStartingVertex(null as never);
        expect(PolyhedralBoundedSolidEulerOperators.lmef(solid, first, opposite, 100)).toBeNull();
        first!.setStartingVertex(vertex);
        first!.setParentLoop(null as never);
        expect(PolyhedralBoundedSolidEulerOperators.lmef(solid, first, opposite, 100)).toBeNull();
        first!.setParentLoop(loop);
        expectBox(solid);
    });

    it("given_aFaceWithARing_when_joinedAsARing_then_isRejected", () => {
        // 1. Arrange
        const solid = createBox();
        const face = solid.getPolygonsList().get(0);
        const start = outerLoop(solid, 0).getBoundaryStartHalfEdge();
        addVertexRing(
            solid,
            face!,
            100,
            start!
                .getStartingVertex()
                .getPosition()
                .add(start!.next()!.next()!.getStartingVertex().getPosition())
                .multiply(0.5),
        );

        // Action
        const joined = PolyhedralBoundedSolidEulerOperators.lkfmrh(solid, solid.getPolygonsList().get(1), face);

        // Assert
        expect(joined).toBe(false);
        expect(solid.getPolygonsList().size()).toBe(6);
        expect(face!.getBoundariesList().size()).toBe(2);

        // Action: the ring becomes the outer loop of a new face
        const ring = face!.getBoundariesList().get(1);
        const created = PolyhedralBoundedSolidEulerOperators.lmikrh(solid, ring!, 50);

        // Assert
        expect(created.getId()).toBe(50);
        expect(created.getBoundariesList().get(0)).toBe(ring);
        expect(face!.getBoundariesList().size()).toBe(1);
        expect(solid.getPolygonsList().size()).toBe(7);
    });

    it("given_facesWithoutTwoLoopsThatMatch_when_glued_then_theSolidStaysAsItWas", () => {
        // 1. Arrange
        const solid = createBox();
        const withRing = createBox();
        const face = withRing.getPolygonsList().get(0);
        const start = outerLoop(withRing, 0).getBoundaryStartHalfEdge();
        addVertexRing(
            withRing,
            face!,
            100,
            start!
                .getStartingVertex()
                .getPosition()
                .add(start!.next()!.next()!.getStartingVertex().getPosition())
                .multiply(0.5),
        );
        const none: _PolyhedralBoundedSolidFace | null = null;

        // Action
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, 999);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, none);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solid, solid.getPolygonsList().get(0)!.getId());
        PolyhedralBoundedSolidTopologyEditing.loopGlue(withRing, face);

        // Assert
        expectBox(solid);
        expect(face!.getBoundariesList().size()).toBe(2);
        expect(withRing.getVerticesList().size()).toBe(9);
    });

    it("given_ringsOfOneVertex_when_glued_then_theyAreRemoved", () => {
        // 1. Arrange
        // Two rings on the same place, a ring on a corner, and the same one as the first loop
        const twoRings = createBox();
        const face1 = twoRings.getPolygonsList().get(0);
        const start = outerLoop(twoRings, 0).getBoundaryStartHalfEdge();
        const center = start!
            .getStartingVertex()
            .getPosition()
            .add(start!.next()!.next()!.getStartingVertex().getPosition())
            .multiply(0.5);
        addVertexRing(twoRings, face1!, 100, center);
        addVertexRing(twoRings, face1!, 101, center);
        const corner = createBox();
        const face2 = corner.getPolygonsList().get(0);
        addVertexRing(corner, face2!, 100, start!.getStartingVertex().getPosition());
        const cornerFirst = createBox();
        const face3 = cornerFirst.getPolygonsList().get(0);
        addVertexRing(cornerFirst, face3!, 100, start!.getStartingVertex().getPosition());
        PolyhedralBoundedSolidEulerOperators.lringmv(cornerFirst, face3!.getBoundariesList().get(1), face3, true);

        // Action
        PolyhedralBoundedSolidTopologyEditing.loopGlue(twoRings, face1);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(corner, face2);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(cornerFirst, face3);

        // Assert
        expect(face1!.getBoundariesList().size()).toBe(1);
        expect(face1!.getBoundariesList().get(0)!.getHalfEdgesList().size()).toBe(4);
        expect(face2!.getBoundariesList().size()).toBe(1);
        expect(face2!.getBoundariesList().get(0)!.getHalfEdgesList().size()).toBe(4);
        expect(face3!.getBoundariesList().size()).toBe(1);
        expect(face3!.getBoundariesList().get(0)!.getHalfEdgesList().size()).toBe(4);
    });

    it("given_aColumnThroughAFace_when_maximized_then_theColumnIsAShellOfItsOwn", () => {
        // 1. Arrange
        // The upper face of a box has two coincident rings (a box above and one
        // below), and there is a third box over the same place
        const solid = createBox();
        const below = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.25);
        const above = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 1.0, 0.0, 0.0, 1.0);
        const third = PolyhedralBoundedSolidTestFixtures.createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75);
        solid.merge(below);
        solid.merge(above);
        solid.merge(third);
        const top = faceWithPlane(solid, 0.5, 1.0, 0);
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solid, top, faceWithPlane(solid, 0.5, 1.0, 1));
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solid, top, faceWithPlane(solid, 0.5, -1.0, 0));
        expect(top!.getBoundariesList().size()).toBe(3);

        // Action
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);

        // Assert: the third box is over the first one, whose upper face is now its ring
        const summary = PolyhedralBoundedSolidTopologySummary.from(solid);
        expect(solid.getVerticesList().size()).toBe(24);
        expect(solid.getEdgesList().size()).toBe(36);
        expect(solid.getPolygonsList().size()).toBe(17);
        expect(summary.getShellCount()).toBe(2);
        expect(summary.getAdjustedEulerCharacteristic()).toBe(4);
        expect(_PolyhedralBoundedSolidTopologicalValidator.validateTopologicalIntegrity(solid)).toBe(true);
    });
});
