import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Vertex } from "vsdk/toolkit/environment/geometry/element/Vertex.js";
import { QuadMesh } from "vsdk/toolkit/environment/geometry/surface/QuadMesh.js";

// Two unit quads with the edge x = 0 in common: one on z = 0, the other on x = 0
function buildCorner(): QuadMesh {
    const mesh = new QuadMesh();
    mesh.initVertexPositionsArray(6);
    mesh.getVertexPositions()!.set([0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1]);
    mesh.initQuadArrays(2);
    mesh.setQuadAt(0, 0, 1, 2, 3);
    mesh.setQuadAt(1, 0, 3, 5, 4);
    return mesh;
}

function expectNumbers(actual: ArrayLike<number> | null, expected: number[]): void {
    expect(actual).toHaveLength(expected.length);
    expected.forEach((value, i) => {
        expect(actual![i]).toBeCloseTo(value, 9);
    });
}

describe("QuadMeshTest", () => {
    it("given only positions and normals when a vertex is set then it is read back", () => {
        // 1. Arrange
        const mesh = buildCorner();
        mesh.initVertexNormalsArray();
        const out = new Vertex(new Vector3Dd(), new Vector3Dd(0, 1, 0), 7, 8);

        // Action
        mesh.setVertexAt(2, new Vertex(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1), 5, 6));
        mesh.getVertexAt(2, out);

        // Assert
        expect(out.getPosition()).toEqual(new Vector3Dd(1, 2, 3));
        expect(out.getNormal()).toEqual(new Vector3Dd(0, 0, 1));
        expect(out.getU()).toBe(7);
        expect(out.getV()).toBe(8);
    });

    it("given two quads when calculating normals then the common vertices have the average", () => {
        // 1. Arrange
        const mesh = buildCorner();
        const half = Math.sqrt(0.5);

        // Action
        mesh.calculateNormals();
        mesh.calculateNormals();

        // Assert
        expectNumbers(mesh.getVertexNormals(), [half, 0, half, 0, 0, 1, 0, 0, 1, half, 0, half, 1, 0, 0, 1, 0, 0]);
    });

    it("given a quad with a wrong index when calculating normals then it is skipped", () => {
        // 1. Arrange
        const mesh = buildCorner();
        mesh.setQuadAt(1, 0, 3, 5, 6);

        // Action
        mesh.calculateNormals();

        // Assert
        expectNumbers(mesh.getVertexNormals(), [0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0]);
    });
});
