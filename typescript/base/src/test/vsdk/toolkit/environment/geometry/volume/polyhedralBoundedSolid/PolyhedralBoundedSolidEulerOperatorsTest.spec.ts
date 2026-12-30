import { describe, expect, it } from "vitest";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Collections } from "java/util/Collections.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import type { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { PolyhedralBoundedSolidTestFixtures } from "./PolyhedralBoundedSolidTestFixtures.js";

/**
Direct regression suite for the local and same-shell Euler operators.

<p>Traceability: [MANT1988] Ch. 9.2 skeletal/local/global
manipulations; Ch. 11.3 low-level Euler operators, including Programs
11.5-11.8 and the inverse-operator exercises; and Ch. 11.5 high-level
wrappers over the low-level operators.</p>
 */
describe("PolyhedralBoundedSolidEulerOperatorsTest", () => {
    class TopologicalSignature {
        public readonly faceCount: number;
        public readonly edgeCount: number;
        public readonly vertexCount: number;
        public readonly loopsPerFace: ArrayList<number>;
        public readonly loopHalfEdgeCounts: ArrayList<number>;

        private constructor(solid: PolyhedralBoundedSolid) {
            let i: number;
            let j: number;

            this.faceCount = solid.getPolygonsList().size();
            this.edgeCount = solid.getEdgesList().size();
            this.vertexCount = solid.getVerticesList().size();
            this.loopsPerFace = new ArrayList<number>();
            this.loopHalfEdgeCounts = new ArrayList<number>();

            for (i = 0; i < solid.getPolygonsList().size(); i++) {
                const face = solid.getPolygonsList().get(i)!;
                this.loopsPerFace.add(face.getBoundariesList().size());
                for (j = 0; j < face.getBoundariesList().size(); j++) {
                    this.loopHalfEdgeCounts.add(face.getBoundariesList().get(j)!.getHalfEdgesList().size());
                }
            }
            Collections.sort(this.loopsPerFace);
            Collections.sort(this.loopHalfEdgeCounts);
        }

        public static from(solid: PolyhedralBoundedSolid): TopologicalSignature {
            return new TopologicalSignature(solid);
        }

        public equals(other: TopologicalSignature): boolean {
            if (this === other) {
                return true;
            }
            return (
                this.faceCount === other.faceCount &&
                this.edgeCount === other.edgeCount &&
                this.vertexCount === other.vertexCount &&
                JSON.stringify(this.loopsPerFace.toArray()) === JSON.stringify(other.loopsPerFace.toArray()) &&
                JSON.stringify(this.loopHalfEdgeCounts.toArray()) === JSON.stringify(other.loopHalfEdgeCounts.toArray())
            );
        }

        public toString(): string {
            return (
                "TopologicalSignature{" +
                "faces=" +
                this.faceCount +
                ", edges=" +
                this.edgeCount +
                ", vertices=" +
                this.vertexCount +
                ", loopsPerFace=" +
                this.loopsPerFace +
                ", loopHalfEdgeCounts=" +
                this.loopHalfEdgeCounts +
                "}"
            );
        }
    }

    function createSkeletalSolid(): PolyhedralBoundedSolid {
        const solid = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(0.0, 0.0, 0.0), 1, 1);
        return solid;
    }

    function createThreeEdgeWire(): PolyhedralBoundedSolid {
        const solid = createSkeletalSolid();
        let he = solid.findFace(1)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;

        PolyhedralBoundedSolidEulerOperators.lmev(solid, he, he, 2, new Vector3Dd(1.0, 0.0, 0.0));
        he = solid.findVertex(2)!.getEmanatingHalfEdge()!;
        PolyhedralBoundedSolidEulerOperators.lmev(solid, he, he, 3, new Vector3Dd(1.0, 1.0, 0.0));
        he = solid.findVertex(3)!.getEmanatingHalfEdge()!;
        PolyhedralBoundedSolidEulerOperators.lmev(solid, he, he, 4, new Vector3Dd(0.0, 1.0, 0.0));
        return solid;
    }

    function createPlanarFaceWithBridgeToHoleSeed(): PolyhedralBoundedSolid {
        const solid = createSkeletalSolid();
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            solid.findFace(1)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge(),
            solid.findFace(1)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge(),
            2,
            new Vector3Dd(1.0, 0.0, 0.0),
        );
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            solid.findVertex(2)!.getEmanatingHalfEdge(),
            solid.findVertex(2)!.getEmanatingHalfEdge(),
            3,
            new Vector3Dd(1.0, 1.0, 0.0),
        );
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            solid.findVertex(3)!.getEmanatingHalfEdge(),
            solid.findVertex(3)!.getEmanatingHalfEdge(),
            4,
            new Vector3Dd(0.0, 1.0, 0.0),
        );
        PolyhedralBoundedSolidEulerOperators.lmef(
            solid,
            solid.findFace(1)!.findHalfEdge(4)!,
            solid.findFace(1)!.findHalfEdge(1)!,
            2,
        );
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            solid.findFace(1)!.findHalfEdge(1),
            solid.findFace(1)!.findHalfEdge(1),
            5,
            new Vector3Dd(0.25, 0.25, 0.0),
        );
        return solid;
    }

    function firstDistinctHalfEdgesStartingAtSameVertex(
        solid: PolyhedralBoundedSolid,
    ): _PolyhedralBoundedSolidHalfEdge[] {
        let i: number;
        let j: number;

        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            let a = solid.getPolygonsList().get(i)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
            do {
                for (j = i; j < solid.getPolygonsList().size(); j++) {
                    let b = solid.getPolygonsList().get(j)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
                    do {
                        if (a !== b && a.getStartingVertex() === b.getStartingVertex()) {
                            return [a, b];
                        }
                        b = b.next()!;
                    } while (
                        b !== solid.getPolygonsList().get(j)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()
                    );
                }
                a = a.next()!;
            } while (a !== solid.getPolygonsList().get(i)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge());
        }
        throw new IllegalStateException("Expected at least one split vertex.");
    }

    it("given_emptySolid_when_mvfs_then_createsSkeletalHalfEdgeStructure", () => {
        // 1. Arrange
        const solid = new PolyhedralBoundedSolid();

        // Action
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(1.0, 2.0, 3.0), 7, 11);

        // Assert
        const face = solid.getPolygonsList().get(0)!;
        const loop = face.getBoundariesList().get(0)!;
        const halfEdge = loop.getBoundaryStartHalfEdge()!;
        expect(solid.getPolygonsList().size()).toBe(1);
        expect(solid.getVerticesList().size()).toBe(1);
        expect(solid.getEdgesList().size()).toBe(0);
        expect(solid.getMaxVertexId()).toBe(7);
        expect(solid.getMaxFaceId()).toBe(11);

        expect(face.getParentSolid()).toBe(solid);
        expect(loop.getParentFace()).toBe(face);
        expect(loop.getHalfEdgesList().size()).toBe(1);
        expect(halfEdge.getParentEdge()).toBeNull();
        expect(halfEdge.getParentLoop()).toBe(loop);
        expect(halfEdge.getStartingVertex()).toBe(solid.getVerticesList().get(0));

        // Action
        const nextValue = halfEdge.next();

        // Assert
        expect(nextValue).toBe(halfEdge);
        expect(halfEdge.previous()).toBe(halfEdge);
    });

    it("given_skeletalSolid_when_lmevReceivesSameHalfEdge_then_createsStrut", () => {
        // 1. Arrange
        const solid = createSkeletalSolid();
        const seed = solid.findFace(1)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(solid, seed, seed, 2, new Vector3Dd(1.0, 0.0, 0.0));

        // Assert
        expect(solid.getPolygonsList().size()).toBe(1);
        expect(solid.getEdgesList().size()).toBe(1);
        expect(solid.getVerticesList().size()).toBe(2);
        expect(solid.findFace(1)!.getBoundariesList().get(0)!.getHalfEdgesList().size()).toBe(2);

        const edge = solid.getEdgesList().get(0)!;
        expect(edge.getLeftHalf()).not.toBeNull();
        expect(edge.getRightHalf()).not.toBeNull();
        expect(edge.getLeftHalf()!.getParentLoop()).toBe(edge.getRightHalf()!.getParentLoop());
        expect(edge.getLeftHalf()!.mirrorHalfEdge()).toBe(edge.getRightHalf());
        expect(edge.getRightHalf()!.mirrorHalfEdge()).toBe(edge.getLeftHalf());
        expect(edge.getRightHalf()!.getStartingVertex().getId()).toBe(2);
        expect(edge.getLeftHalf()!.getStartingVertex().getId()).toBe(1);
    });

    it("given_strut_when_lkevKillsItsEdge_then_returnsToSkeletalState", () => {
        // 1. Arrange
        const solid = createSkeletalSolid();
        const seed = solid.findFace(1)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        PolyhedralBoundedSolidEulerOperators.lmev(solid, seed, seed, 2, new Vector3Dd(1.0, 0.0, 0.0));
        const edge = solid.getEdgesList().get(0)!;

        // Action
        PolyhedralBoundedSolidEulerOperators.lkev(solid, edge.getRightHalf()!, edge.getLeftHalf()!);

        // Assert
        expect(solid.getEdgesList().size()).toBe(0);
        expect(solid.getVerticesList().size()).toBe(1);
        expect(solid.getPolygonsList().size()).toBe(1);
        expect(solid.findFace(1)!.getBoundariesList().get(0)!.getHalfEdgesList().size()).toBe(1);
        expect(solid.findFace(1)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getParentEdge()).toBeNull();
    });

    it("given_boxVertexNeighborhood_when_lmevSplitsVertex_then_addsOneEdgeAndOneVertex", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const pair = firstDistinctHalfEdgesStartingAtSameVertex(solid);
        const faceCount = solid.getPolygonsList().size();
        const edgeCount = solid.getEdgesList().size();
        const vertexCount = solid.getVerticesList().size();
        const newVertexId = solid.getMaxVertexId() + 1;

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            pair[0]!,
            pair[1]!,
            newVertexId,
            pair[0]!.getStartingVertex().getPosition(),
        );

        // Assert
        expect(solid.getPolygonsList().size()).toBe(faceCount);
        expect(solid.getEdgesList().size()).toBe(edgeCount + 1);
        expect(solid.getVerticesList().size()).toBe(vertexCount + 1);
        expect(solid.findVertex(newVertexId)).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });

    it("given_openWire_when_lmefClosesLoop_then_addsOneEdgeAndOneFace", () => {
        // 1. Arrange
        const solid = createThreeEdgeWire();
        const face = solid.findFace(1)!;
        const he1 = face.findHalfEdge(4)!;
        const he2 = face.findHalfEdge(1)!;
        const edgeCount = solid.getEdgesList().size();
        const vertexCount = solid.getVerticesList().size();

        // Action
        const newFace = PolyhedralBoundedSolidEulerOperators.lmef(solid, he1, he2, 2);

        // Assert
        expect(newFace).not.toBeNull();
        expect(solid.getPolygonsList().size()).toBe(2);
        expect(solid.getEdgesList().size()).toBe(edgeCount + 1);
        expect(solid.getVerticesList().size()).toBe(vertexCount);
        expect(newFace!.getBoundariesList().size()).toBe(1);
        expect(newFace!.getBoundariesList().get(0)!.getHalfEdgesList().size()).toBeGreaterThanOrEqual(1);
    });

    it("given_lmefResult_when_lkefKillsCreatedEdge_then_mergesFaces", () => {
        // 1. Arrange
        const solid = createThreeEdgeWire();
        const face = solid.findFace(1)!;
        const newFace = PolyhedralBoundedSolidEulerOperators.lmef(
            solid,
            face.findHalfEdge(4)!,
            face.findHalfEdge(1)!,
            2,
        )!;
        const edgeToKill = newFace.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getParentEdge()!;
        const edgeCount = solid.getEdgesList().size();

        // Action
        PolyhedralBoundedSolidEulerOperators.lkef(solid, edgeToKill.getRightHalf()!, edgeToKill.getLeftHalf()!);

        // Assert
        expect(solid.getPolygonsList().size()).toBe(1);
        expect(solid.getEdgesList().size()).toBe(edgeCount - 1);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });

    it("given_faceWithBridgeEdge_when_lkemrKillsEdge_then_createsRing", () => {
        // 1. Arrange
        const solid = createPlanarFaceWithBridgeToHoleSeed();
        const face = solid.findFace(1)!;
        const he1 = face.findHalfEdge(1, 5)!;
        const he2 = face.findHalfEdge(5, 1)!;
        const edgeCount = solid.getEdgesList().size();
        const loopCount = face.getBoundariesList().size();

        // Action
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, he1, he2);

        // Assert
        expect(solid.getEdgesList().size()).toBe(edgeCount - 1);
        expect(face.getBoundariesList().size()).toBe(loopCount + 1);
    });

    it("given_lkemrResult_when_lmekrConnectsLoops_then_restoresSingleLoop", () => {
        // 1. Arrange
        const solid = createPlanarFaceWithBridgeToHoleSeed();
        const face = solid.findFace(1)!;
        const he1 = face.findHalfEdge(1, 5)!;
        const he2 = face.findHalfEdge(5, 1)!;
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, he1, he2);
        const edgeCount = solid.getEdgesList().size();
        const outer = face.getBoundariesList().get(0)!;
        const ring = face.getBoundariesList().get(1)!;

        // Action
        PolyhedralBoundedSolidEulerOperators.lmekr(
            solid,
            outer.getBoundaryStartHalfEdge()!,
            ring.getBoundaryStartHalfEdge()!,
        );

        // Assert
        expect(solid.getEdgesList().size()).toBe(edgeCount + 1);
        expect(face.getBoundariesList().size()).toBe(1);
    });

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
    it("given_faceWithTwoRings_when_lmekrMergesTheOuterLoopIntoARing_then_mergedLoopIsTheOuterLoop", () => {
        // 1. Arrange
        // A square face with two strut rings, {5,6} and {7,8}.
        const solid = createPlanarFaceWithBridgeToHoleSeed();
        const face = solid.findFace(1)!;

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            solid.findVertex(5)!.getEmanatingHalfEdge(),
            solid.findVertex(5)!.getEmanatingHalfEdge(),
            6,
            new Vector3Dd(0.4, 0.3, 0.0),
        );
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, face.findHalfEdge(1, 5), face.findHalfEdge(5, 1));
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            face.findHalfEdge(3),
            face.findHalfEdge(3),
            7,
            new Vector3Dd(0.75, 0.75, 0.0),
        );
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            solid.findVertex(7)!.getEmanatingHalfEdge(),
            solid.findVertex(7)!.getEmanatingHalfEdge(),
            8,
            new Vector3Dd(0.6, 0.7, 0.0),
        );
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, face.findHalfEdge(3, 7), face.findHalfEdge(7, 3));

        // Assert
        const outer = face.getBoundariesList().get(0)!;
        expect(face.getBoundariesList().size()).toBe(3);

        // Action
        const firstRing = loopThrough(face, 5);
        const secondRing = loopThrough(face, 7);

        // The ring half-edge first, the outer half-edge second.
        PolyhedralBoundedSolidEulerOperators.lmekr(
            solid,
            firstRing!.getBoundaryStartHalfEdge()!,
            outer.getBoundaryStartHalfEdge()!,
        );

        // Assert
        expect(firstRing).not.toBe(outer);
        expect(firstRing).not.toBe(secondRing);

        expect(face.getBoundariesList().size()).toBe(2);
        expect(face.getBoundariesList().get(0)).toBe(firstRing);
        expect(face.getBoundariesList().get(1)).toBe(secondRing);
        expect(loopThrough(face, 1)).toBe(face.getBoundariesList().get(0));
        expect(loopThrough(face, 3)).toBe(face.getBoundariesList().get(0));
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });

    function loopThrough(face: _PolyhedralBoundedSolidFace, vertexId: number): _PolyhedralBoundedSolidLoop | null {
        let i: number;
        let j: number;

        for (i = 0; i < face.getBoundariesList().size(); i++) {
            const loop = face.getBoundariesList().get(i)!;
            for (j = 0; j < loop.getHalfEdgesList().size(); j++) {
                if (loop.getHalfEdgesList().get(j)!.getStartingVertex().getId() === vertexId) {
                    return loop;
                }
            }
        }
        return null;
    }

    it("given_faceWithRing_when_lringmvReordersOuterLoop_then_keepsSameFace", () => {
        // 1. Arrange
        const solid = createPlanarFaceWithBridgeToHoleSeed();
        const face = solid.findFace(1)!;
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, face.findHalfEdge(1, 5)!, face.findHalfEdge(5, 1)!);
        const ring = face.getBoundariesList().get(1)!;

        // Action
        const movedToOuter = PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, face, true);
        const ringBecameOuter = face.getBoundariesList().get(0) === ring;
        const movedBackToInner = PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, face, false);

        // Assert
        expect(movedToOuter).toBe(true);
        expect(ringBecameOuter).toBe(true);
        expect(movedBackToInner).toBe(true);
        expect(face.getBoundariesList().get(0)).not.toBe(ring);
        expect(ring.getParentFace()).toBe(face);
    });

    it("given_faceWithRing_when_lringmvMovesLoopToAnotherFace_then_updatesOwnership", () => {
        // 1. Arrange
        const solid = createPlanarFaceWithBridgeToHoleSeed();
        const sourceFace = solid.findFace(1)!;
        const targetFace = solid.findFace(2)!;
        PolyhedralBoundedSolidEulerOperators.lkemr(
            solid,
            sourceFace.findHalfEdge(1, 5)!,
            sourceFace.findHalfEdge(5, 1)!,
        );
        const ring = sourceFace.getBoundariesList().get(1)!;
        const sourceLoopCount = sourceFace.getBoundariesList().size();
        const targetLoopCount = targetFace.getBoundariesList().size();

        // Action
        const result = PolyhedralBoundedSolidEulerOperators.lringmv(solid, ring, targetFace, false);

        // Assert
        expect(result).toBe(true);
        expect(sourceFace.getBoundariesList().size()).toBe(sourceLoopCount - 1);
        expect(targetFace.getBoundariesList().size()).toBe(targetLoopCount + 1);
        expect(ring.getParentFace()).toBe(targetFace);
        expect(targetFace.getBoundariesList().get(0)).not.toBe(ring);
    });

    it("given_skeletalSolid_when_kvfs_then_clearsSolid", () => {
        // 1. Arrange
        const solid = createSkeletalSolid();

        // Action
        PolyhedralBoundedSolidEulerOperators.kvfs(solid);

        // Assert
        expect(solid.getPolygonsList().size()).toBe(0);
        expect(solid.getEdgesList().size()).toBe(0);
        expect(solid.getVerticesList().size()).toBe(0);
    });

    it("given_skeletalSolid_when_smev_then_delegatesToRobustLmev", () => {
        // 1. Arrange
        const solid = createSkeletalSolid();

        // Action
        const result = PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2, new Vector3Dd(1.0, 0.0, 0.0));

        // Assert
        expect(result).toBe(true);
        expect(solid.getPolygonsList().size()).toBe(1);
        expect(solid.getEdgesList().size()).toBe(1);
        expect(solid.getVerticesList().size()).toBe(2);
    });

    it("given_boxVertexNeighborhood_when_mev_then_splitsVertex", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const pair = firstDistinctHalfEdgesStartingAtSameVertex(solid);
        const vertexCount = solid.getVerticesList().size();
        const edgeCount = solid.getEdgesList().size();
        const newVertexId = solid.getMaxVertexId() + 1;

        // Action
        const result = PolyhedralBoundedSolidEulerOperators.mev(
            solid,
            pair[0]!.getParentLoop().getParentFace().getId(),
            pair[1]!.getParentLoop().getParentFace().getId(),
            pair[0]!.getStartingVertex().getId(),
            pair[0]!.next()!.getStartingVertex().getId(),
            pair[1]!.next()!.getStartingVertex().getId(),
            newVertexId,
            pair[0]!.getStartingVertex().getPosition(),
        );

        // Assert
        expect(result).toBe(true);
        expect(solid.getVerticesList().size()).toBe(vertexCount + 1);
        expect(solid.getEdgesList().size()).toBe(edgeCount + 1);
        expect(solid.findVertex(newVertexId)).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });

    it("given_openWire_when_smef_then_closesLoop", () => {
        // 1. Arrange
        const solid = createThreeEdgeWire();

        // Action
        const result = PolyhedralBoundedSolidEulerOperators.smef(solid, 1, 4, 1, 2);

        // Assert
        expect(result).toBe(true);
        expect(solid.getPolygonsList().size()).toBe(2);
        expect(solid.getEdgesList().size()).toBe(4);
    });

    it("given_openWire_when_mef_then_closesLoop", () => {
        // 1. Arrange
        const solid = createThreeEdgeWire();
        const face = solid.findFace(1)!;
        const he1 = face.findHalfEdge(4)!;
        const he2 = face.findHalfEdge(1)!;

        // Action
        const result = PolyhedralBoundedSolidEulerOperators.mef(
            solid,
            1,
            1,
            he1.getStartingVertex().getId(),
            he1.next()!.getStartingVertex().getId(),
            he2.getStartingVertex().getId(),
            he2.next()!.getStartingVertex().getId(),
            2,
        );

        // Assert
        expect(result).toBe(true);
        expect(solid.getPolygonsList().size()).toBe(2);
        expect(solid.getEdgesList().size()).toBe(4);
    });

    it("given_faceWithBridgeEdge_when_kemr_then_createsRing", () => {
        // 1. Arrange
        const solid = createPlanarFaceWithBridgeToHoleSeed();
        const face = solid.findFace(1)!;
        const loopCount = face.getBoundariesList().size();

        // Action
        const result = PolyhedralBoundedSolidEulerOperators.kemr(solid, 1, 1, 1, 5, 5, 1);

        // Assert
        expect(result).toBe(true);
        expect(face.getBoundariesList().size()).toBe(loopCount + 1);
    });

    it("given_twoFaces_when_kfmrh_then_secondFaceBecomesInnerLoop", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const face1 = solid.getPolygonsList().get(0)!;
        const face2 = solid.getPolygonsList().get(1)!;
        const faceCount = solid.getPolygonsList().size();
        const loopCount = face1.getBoundariesList().size();

        // Action
        const result = PolyhedralBoundedSolidEulerOperators.kfmrh(solid, face1.getId(), face2.getId());

        // Assert
        expect(result).toBe(true);
        expect(solid.getPolygonsList().size()).toBe(faceCount - 1);
        expect(face1.getBoundariesList().size()).toBe(loopCount + face2.getBoundariesList().size());
        expect(solid.findFace(face2.getId())).toBeNull();
    });

    it("given_boxNeighborhood_when_lmevThenLkev_then_restoresTopologicalIdentity", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const before = TopologicalSignature.from(solid);
        const pair = firstDistinctHalfEdgesStartingAtSameVertex(solid);
        const newVertexId = solid.getMaxVertexId() + 1;

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            pair[0]!,
            pair[1]!,
            newVertexId,
            pair[0]!.getStartingVertex().getPosition(),
        );
        const newVertexHalfEdge = solid.findVertex(newVertexId)!.getEmanatingHalfEdge()!;
        PolyhedralBoundedSolidEulerOperators.lkev(solid, newVertexHalfEdge, newVertexHalfEdge.mirrorHalfEdge()!);
        const signature = TopologicalSignature.from(solid);

        // Assert
        expect(signature.equals(before)).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });

    it("given_openWire_when_lmefThenLkef_then_restoresTopologicalIdentity", () => {
        // 1. Arrange
        const solid = createThreeEdgeWire();

        // Action
        const before = TopologicalSignature.from(solid);
        const face = solid.findFace(1)!;
        const newFace = PolyhedralBoundedSolidEulerOperators.lmef(
            solid,
            face.findHalfEdge(4)!,
            face.findHalfEdge(1)!,
            2,
        )!;
        const edgeToKill = newFace.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getParentEdge()!;

        PolyhedralBoundedSolidEulerOperators.lkef(solid, edgeToKill.getRightHalf()!, edgeToKill.getLeftHalf()!);
        const signature = TopologicalSignature.from(solid);

        // Assert
        expect(signature.equals(before)).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });

    it("given_faceWithBridge_when_lkemrThenLmekr_then_restoresTopologicalIdentity", () => {
        // 1. Arrange
        const solid = createPlanarFaceWithBridgeToHoleSeed();

        // Action
        const before = TopologicalSignature.from(solid);
        const face = solid.findFace(1)!;
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, face.findHalfEdge(1, 5)!, face.findHalfEdge(5, 1)!);
        const outer = face.getBoundariesList().get(0)!;
        const ring = face.getBoundariesList().get(1)!;

        PolyhedralBoundedSolidEulerOperators.lmekr(
            solid,
            outer.getBoundaryStartHalfEdge()!,
            ring.getBoundaryStartHalfEdge()!,
        );
        const signature = TopologicalSignature.from(solid);

        // Assert
        expect(signature.equals(before)).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });

    it("given_twoFaces_when_lkfmrhThenLmfkrh_then_restoresTopologicalIdentity", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);

        // Action
        const before = TopologicalSignature.from(solid);
        const face1 = solid.getPolygonsList().get(0)!;
        const face2 = solid.getPolygonsList().get(1)!;
        const newFaceId = solid.getMaxFaceId() + 1;

        PolyhedralBoundedSolidEulerOperators.lkfmrh(solid, face1, face2);
        const loopToPromote = face1.getBoundariesList().get(face1.getBoundariesList().size() - 1)!;
        PolyhedralBoundedSolidEulerOperators.lmfkrh(solid, loopToPromote, newFaceId);
        const signature = TopologicalSignature.from(solid);

        // Assert
        expect(signature.equals(before)).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });

    it("given_skeletalSolid_when_twoStrutsThenLmef_then_createsTriangularLaminaTopology", () => {
        // 1. Arrange
        const solid = createSkeletalSolid();
        const seed = solid.findFace(1)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(solid, seed, seed, 2, new Vector3Dd(1.0, 0.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.lmev(
            solid,
            solid.findVertex(2)!.getEmanatingHalfEdge(),
            solid.findVertex(2)!.getEmanatingHalfEdge(),
            3,
            new Vector3Dd(0.0, 1.0, 0.0),
        );
        PolyhedralBoundedSolidEulerOperators.lmef(
            solid,
            solid.findFace(1)!.findHalfEdge(3)!,
            solid.findFace(1)!.findHalfEdge(1)!,
            2,
        );

        // Assert
        expect(solid.getPolygonsList().size()).toBe(2);
        expect(solid.getEdgesList().size()).toBe(3);
        expect(solid.getVerticesList().size()).toBe(3);

        // Action
        const signature = TopologicalSignature.from(solid);

        // Assert
        expect(signature.loopHalfEdgeCounts.toArray()).toEqual([3, 3]);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });
});
