import { describe, expect, it } from "vitest";
import { _PolyhedralBoundedSolidIdNamespace } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.js";
import { PolyhedralBoundedSolidTestFixtures } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTestFixtures.js";

/** Identifiers of the faces and vertices made during a set operation ([MANT1988] 15.4). */
describe("PolyhedralBoundedSolidIdNamespaceTest", () => {
    it("given_twoSolidsWithTheSameIds_when_updated_then_theOnesOfTheFirstAreMoved", () => {
        // 1. Arrange
        const pair = PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        const first = pair[0]!;
        const second = pair[1]!;
        const maxVertex = first.getMaxVertexId();
        const maxFace = first.getMaxFaceId();

        // Action
        _PolyhedralBoundedSolidIdNamespace.updmaxnames(second, first);

        // Assert
        for (let i = 0; i < second.getVerticesList().size(); i++) {
            expect(second.getVerticesList().get(i)!.getId()).toBeGreaterThan(maxVertex);
            expect(second.getVerticesList().get(i)!.getId()).toBeLessThanOrEqual(second.getMaxVertexId());
        }
        for (let i = 0; i < second.getPolygonsList().size(); i++) {
            expect(second.getPolygonsList().get(i)!.getId()).toBeGreaterThan(maxFace);
            expect(second.getPolygonsList().get(i)!.getId()).toBeLessThanOrEqual(second.getMaxFaceId());
        }
    });

    it("given_aNamespace_when_idsAreTaken_then_areNewAndBothSolidsKnowThem", () => {
        // 1. Arrange
        const pair = PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        const first = pair[0]!;
        const second = pair[1]!;
        _PolyhedralBoundedSolidIdNamespace.updmaxnames(second, first);
        const maxVertex = second.getMaxVertexId();
        const maxFace = second.getMaxFaceId();
        const ids = new _PolyhedralBoundedSolidIdNamespace(first, second);

        // Action
        const announcedVertex = ids.peekNextVertexId();
        const announcedFace = ids.peekNextFaceId();
        const firstVertex = ids.nextVertexId(first, second);
        const secondVertex = _PolyhedralBoundedSolidIdNamespace.nextVertexId(first, second, ids);
        const firstFace = ids.nextFaceId(first, second);
        const faceOfOneSolid = ids.nextFaceId(first);

        // Assert
        expect(announcedVertex).toBe(maxVertex + 1);
        expect(announcedFace).toBe(maxFace + 1);
        expect(firstVertex).toBe(maxVertex + 1);
        expect(secondVertex).toBe(maxVertex + 2);
        expect(firstFace).toBe(maxFace + 1);
        expect(faceOfOneSolid).toBe(maxFace + 2);
        expect(first.getMaxVertexId()).toBe(maxVertex + 2);
        expect(second.getMaxVertexId()).toBe(maxVertex + 2);
        expect(first.getMaxFaceId()).toBe(maxFace + 2);
        expect(second.getMaxFaceId()).toBe(maxFace + 1);
    });

    it("given_noNamespace_when_aVertexIdIsTaken_then_followsTheGreatestOfBothSolids", () => {
        // 1. Arrange
        const pair = PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        pair[0]!.setMaxVertexId(50);
        pair[1]!.setMaxVertexId(70);

        // Action
        const greaterInSecond = _PolyhedralBoundedSolidIdNamespace.nextVertexId(pair[0]!, pair[1]!, null);
        const greaterInFirst = _PolyhedralBoundedSolidIdNamespace.nextVertexId(pair[1]!, pair[0]!, null);

        // Assert
        expect(greaterInSecond).toBe(71);
        expect(greaterInFirst).toBe(71);
    });
});
