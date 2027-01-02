import { describe, expect, it } from "vitest";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidTestFixtures } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTestFixtures.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { _PolyhedralBoundedSolidInteriorOverlap } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidInteriorOverlap.js";
import { _PolyhedralBoundedSolidSetNonIntersectingClassifier } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.js";
import { _PolyhedralBoundedSolidSetOperatorVertexFace } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.js";
import { _PolyhedralBoundedSolidSetOperatorVertexVertex } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.js";

/**
The classifiers of the set operations with solids that are empty or have a
face without boundary.
*/
function createBox(x: number): PolyhedralBoundedSolid {
    return PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 1, 1, x, 0, 0);
}

describe("ClassifierDamagedOperandsTest", () => {
    it("given_anEmptySolid_when_classified_then_everythingIsOutsideOfIt", () => {
        // 1. Arrange
        const box = createBox(0);
        const empty = new PolyhedralBoundedSolid();

        // Action / Assert
        expect(
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.classifyPointAgainstSolid(
                empty,
                [],
                new Vector3Dd(0, 0, 0),
            ),
        ).toBe(Geometry.OUTSIDE);
        expect(_PolyhedralBoundedSolidSetNonIntersectingClassifier.interiorsOverlap(empty, box)).toBe(false);
        expect(_PolyhedralBoundedSolidSetNonIntersectingClassifier.interiorsOverlap(box, empty)).toBe(false);
        expect(_PolyhedralBoundedSolidInteriorOverlap.interiorsOverlap(empty, box)).toBe(false);
        expect(_PolyhedralBoundedSolidInteriorOverlap.interiorsOverlap(box, empty)).toBe(false);
    });

    it("given_aFaceWithoutBoundary_when_aWitnessIsAsked_then_thereIsNone", () => {
        // 1. Arrange
        const box = createBox(0);
        const face = box.getPolygonsList().get(0);
        const start = face!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge();

        // Action
        const inTheFace = _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(face);
        face!.getBoundariesList().get(0)!.setBoundaryStartHalfEdge(null);
        const withoutBoundary = _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(face);
        face!.getBoundariesList().get(0)!.setBoundaryStartHalfEdge(start);

        // Assert
        expect(inTheFace).not.toBeNull();
        expect(withoutBoundary).toBeNull();
        expect(_PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(null)).toBeNull();
    });

    it("given_aContact_when_described_then_theTextHasItsTwoParts", () => {
        // 1. Arrange
        const a = createBox(0);
        const b = createBox(1);
        const vertices = new _PolyhedralBoundedSolidSetOperatorVertexVertex();
        const vertexAndFace = new _PolyhedralBoundedSolidSetOperatorVertexFace();
        vertices.setVa(a.getVerticesList().get(0));
        vertices.setVb(b.getVerticesList().get(1));
        vertexAndFace.setV(a.getVerticesList().get(0));
        vertexAndFace.setF(b.getPolygonsList().get(0));

        // Action
        const first = vertices.toString();
        const second = vertexAndFace.toString();

        // Assert
        expect(first).toContain(vertices.getVa()!.toString());
        expect(first).toContain(vertices.getVb()!.toString());
        expect(second).toContain(vertexAndFace.getV()!.toString());
        expect(second).toContain(vertexAndFace.getF()!.toString());
    });
});
