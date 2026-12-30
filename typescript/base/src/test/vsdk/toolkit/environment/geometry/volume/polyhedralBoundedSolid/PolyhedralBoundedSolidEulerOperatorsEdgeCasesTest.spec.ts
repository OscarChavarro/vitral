import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import type { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { PolyhedralBoundedSolidTestFixtures } from "./PolyhedralBoundedSolidTestFixtures.js";

/**
Edge cases of the low-level Euler operators that the main operator suite
(PolyhedralBoundedSolidEulerOperatorsTest) does not reach: empty-loop
special cases, inverse round trips that are continued afterwards, and
back-pointer integrity (vertex -> emanating half-edge).

<p>Traceability: [MANT1988] Ch. 11.2.2 (addhe/delhe special cases for the
edge-less half-edge of an empty loop), Programs 11.6-11.8, Problems 11.3
and 11.4, and the lkemr text of Section 11.3.4 ("the special cases that one
or both of the resulting loops are empty"). Cases marked "hidden defect"
were found by the Fable 5.2 kernel analysis
(doc/polyhedralBoundedSolidDevelopment/Fable5.2Analysis.md, defects E-01 to
E-06) and stay disabled until the production fix lands.</p>
 */
describe("PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest", () => {
    function createSkeletalSolid(): PolyhedralBoundedSolid {
        const solid = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(0.0, 0.0, 0.0), 1, 1);
        return solid;
    }

    /**
    Unit square lamina (faces 1 and 2, vertices 1..4) with a strut from
    vertex 1 to an interior vertex 5 inside face 1.
    */
    function createSquareLaminaWithStrut(): PolyhedralBoundedSolid {
        const solid = createSkeletalSolid();
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2, new Vector3Dd(1.0, 0.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 2, 3, new Vector3Dd(1.0, 1.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 3, 4, new Vector3Dd(0.0, 1.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.lmef(
            solid,
            solid.findFace(1)!.findHalfEdge(4),
            solid.findFace(1)!.findHalfEdge(1),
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

    function loopSizes(face: _PolyhedralBoundedSolidFace): number[] {
        const sizes: number[] = [];
        let i: number;
        for (i = 0; i < face.getBoundariesList().size(); i++) {
            sizes.push(face.getBoundariesList().get(i)!.getHalfEdgesList().size());
        }
        return sizes;
    }

    /**
    Lists every vertex whose emanating half-edge is null, does not start at
    the vertex, or is no longer a member of its parent loop.
    */
    function describeBrokenEmanatingReferences(solid: PolyhedralBoundedSolid): string {
        let report = "";
        let i: number;
        for (i = 0; i < solid.getVerticesList().size(); i++) {
            const vertex = solid.getVerticesList().get(i)!;
            const he = vertex.getEmanatingHalfEdge();
            if (he === null) {
                report += " v" + vertex.getId() + ":null";
                continue;
            }
            if (he.getStartingVertex() !== vertex) {
                report += " v" + vertex.getId() + ":wrongStart";
            }
            const parentLoop = he.getParentLoop() as ReturnType<typeof he.getParentLoop> | null;
            if (parentLoop === null || !parentLoop.getHalfEdgesList().locateWindowAtElem(he)) {
                report += " v" + vertex.getId() + ":notInLoop";
            }
        }
        return report;
    }

    /**
    Defect (fixed) E-01: mvfs -> lmev (strut) -> lkev returns to the skeletal
    count, but the loop's half-edge list is left with a stale head node
    (list defect L-01). The next lmev on the same vertex then yields a
    two-half-edge loop whose next() chain does not visit both half-edges.
    */
    it("given_strutKilledBackToSkeleton_when_newStrutIsAdded_then_loopTraversalVisitsBothHalfEdges", () => {
        // 1. Arrange
        const solid = createSkeletalSolid();
        const loop = solid.findFace(1)!.getBoundariesList().get(0)!;
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2, new Vector3Dd(1.0, 0.0, 0.0));
        const back = loop.halfEdgeVertices(2, 1)!;
        PolyhedralBoundedSolidEulerOperators.lkev(solid, back, back.mirrorHalfEdge());

        // Action
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 3, new Vector3Dd(0.0, 1.0, 0.0));

        // Assert
        const first = loop.getHalfEdgesList().get(0)!;
        const second = loop.getHalfEdgesList().get(1)!;
        expect(loop.getHalfEdgesList().size()).toBe(2);

        // Action
        const firstNextValue = first.next();
        const secondNextValue = second.next();

        // Assert
        expect(firstNextValue).toBe(second);
        expect(secondNextValue).toBe(first);
        expect(first.previous()).toBe(second);
        expect(second.previous()).toBe(first);
    });

    /**
    Defect (fixed) E-02: the lkemr documentation (after [MANT1988] Sec.
    11.3.4) says the arguments can be swapped to choose which component
    stays as the outer loop. With the arguments swapped so that the outer
    component collapses to a single vertex, the operator raises the fatal
    "Case B Should not happen!" instead of leaving an empty (edge-less) loop.
    */
    it("given_strutInsideFace_when_lkemrArgumentsAreSwapped_then_outerLoopBecomesLoneVertex", () => {
        // 1. Arrange
        const solid = createSquareLaminaWithStrut();
        const face = solid.findFace(1)!;
        const edgeCount = solid.getEdgesList().size();

        // Action / Assert
        expect(() =>
            PolyhedralBoundedSolidEulerOperators.lkemr(solid, face.findHalfEdge(5, 1), face.findHalfEdge(1, 5)),
        ).not.toThrow();

        // Assert
        expect(solid.getEdgesList().size()).toBe(edgeCount - 1);
        expect(face.getBoundariesList().size()).toBe(2);

        // Action
        const sorted = loopSizes(face)
            .slice()
            .sort((a, b) => a - b);

        // Assert
        expect(sorted).toEqual([1, 4]);
    });

    /**
    Defect (fixed) E-03: lkemr leaves the vertex of a single-vertex ring with
    a null emanating half-edge, and the inverse lmekr does not restore it,
    so lkemr -> lmekr is not an identity on the vertex back-pointers. Any
    later pass that treats "null emanating half-edge" as "orphan vertex"
    (e.g. remakeEmanatingHalfedgesReferences) will delete a live vertex.
    */
    it("given_loneVertexRing_when_lmekrReconnectsIt_then_everyVertexHasALiveEmanatingHalfEdge", () => {
        // 1. Arrange
        const solid = createSquareLaminaWithStrut();
        const face = solid.findFace(1)!;
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, face.findHalfEdge(1, 5), face.findHalfEdge(5, 1));

        // Action
        PolyhedralBoundedSolidEulerOperators.lmekr(
            solid,
            face.getBoundariesList().get(0)!.halfEdgeVertices(1, 2)!,
            face.getBoundariesList().get(1)!.getBoundaryStartHalfEdge()!,
        );

        // Assert
        expect(face.getBoundariesList().size()).toBe(1);
        expect(describeBrokenEmanatingReferences(solid)).toBe("");
    });

    /**
    Defect (fixed) E-04: lmef(he, he) is documented (after Program 11.7) as
    creating a "circular" face with one edge. The container-based port
    inserts both new half-edges in the old loop and returns a face whose
    loop is empty.
    */
    it("given_sameHalfEdgeTwice_when_lmef_then_newFaceOwnsASingleSelfLoopEdge", () => {
        // 1. Arrange
        const solid = createSquareLaminaWithStrut();
        const face = solid.findFace(1)!;
        const he = face.findHalfEdge(2);
        const oldLoopSize = face.getBoundariesList().get(0)!.getHalfEdgesList().size();

        // Action
        const newFace = PolyhedralBoundedSolidEulerOperators.lmef(solid, he, he, 9);

        // Assert
        const newLoop = newFace!.getBoundariesList().get(0)!;
        expect(newFace).not.toBeNull();
        expect(newLoop.getHalfEdgesList().size()).toBe(1);
        expect(newLoop.getBoundaryStartHalfEdge()!.getParentLoop()).toBe(newLoop);
        expect(face.getBoundariesList().get(0)!.getHalfEdgesList().size()).toBe(oldLoopSize + 1);
    });

    /**
    Defect (fixed) E-05: after lkev removes a strut from a box face, the
    surviving vertex keeps an emanating half-edge that was unlisted from
    its loop (dangling back-pointer). validateIntermediate still reports
    the solid as valid, so the validator has a matching gap.
    */
    it("given_boxWithStrut_when_lkevRemovesStrut_then_everyVertexHasALiveEmanatingHalfEdge", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const face = solid.getPolygonsList().get(0)!;
        const he = face.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        const baseVertexId = he.getStartingVertex().getId();

        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(solid, he, he, 99, new Vector3Dd(0.0, 0.0, -0.5));

        // Assert
        expect(describeBrokenEmanatingReferences(solid)).toBe("");

        // Action
        PolyhedralBoundedSolidEulerOperators.lkev(
            solid,
            face.findHalfEdge(99, baseVertexId),
            face.findHalfEdge(baseVertexId, 99),
        );

        // Assert
        expect(solid.getVerticesList().size()).toBe(8);
        expect(solid.getEdgesList().size()).toBe(12);
        expect(describeBrokenEmanatingReferences(solid)).toBe("");
    });

    /**
    Defect (fixed) E-06: lmef does not check its precondition
    he1.parentLoop == he2.parentLoop ([MANT1988] Sec. 11.3.3). With
    half-edges from two different faces it silently migrates a whole loop,
    returns a non-null face and leaves the solid invalid. A rejected call
    must leave the solid untouched.
    */
    it("given_halfEdgesFromDifferentLoops_when_lmef_then_operationIsRejectedWithoutSideEffects", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const he1 = solid.getPolygonsList().get(0)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge();
        const he2 = solid.getPolygonsList().get(1)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge();

        // Action
        const newFace = PolyhedralBoundedSolidEulerOperators.lmef(solid, he1, he2, 50);

        // Assert
        expect(newFace).toBeNull();
        expect(solid.getPolygonsList().size()).toBe(6);
        expect(solid.getEdgesList().size()).toBe(12);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    });

    /**
    Control case (passes today): the documented default orientation of
    lkemr, where the ring collapses to a single vertex.
    */
    it("given_strutInsideFace_when_lkemr_then_ringIsALoneVertexWithoutEdge", () => {
        // 1. Arrange
        const solid = createSquareLaminaWithStrut();
        const face = solid.findFace(1)!;

        // Action
        PolyhedralBoundedSolidEulerOperators.lkemr(solid, face.findHalfEdge(1, 5), face.findHalfEdge(5, 1));

        // Assert
        const ring = face.getBoundariesList().get(1)!;
        expect(face.getBoundariesList().size()).toBe(2);
        expect(ring.getHalfEdgesList().size()).toBe(1);
        expect(ring.getBoundaryStartHalfEdge()!.getParentEdge()).toBeNull();
        expect(ring.getBoundaryStartHalfEdge()!.getStartingVertex().getId()).toBe(5);
    });
});
