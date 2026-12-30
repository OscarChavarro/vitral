import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Triangle } from "vsdk/toolkit/environment/geometry/element/Triangle.js";
import { Vertex } from "vsdk/toolkit/environment/geometry/element/Vertex.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";

const CUBE_TRIANGLES = [
    [0, 2, 1],
    [1, 2, 3],
    [4, 5, 6],
    [5, 7, 6],
    [0, 1, 4],
    [1, 5, 4],
    [2, 6, 3],
    [3, 6, 7],
    [0, 4, 2],
    [2, 4, 6],
    [1, 3, 5],
    [3, 7, 5],
] as const;

const textureU = (x: number, y: number): number => x + 2 * y;
const textureV = (y: number, z: number): number => z - y;

// Cube of side 2 around the origin, with the normals to the outside. The
// texture coordinates and colors are linear functions of the position.
// Triangles 0 to 3 have the material 0, 4 to 7 the 1 and 8 to 11 the 2.
function buildCube(): TriangleMesh {
    const vertexes: Vertex[] = [];
    for (let i = 0; i < 8; i++) {
        const p = new Vector3Dd((i & 1) * 2 - 1, ((i >> 1) & 1) * 2 - 1, (i >> 2) * 2 - 1);
        vertexes.push(new Vertex(p, p, textureU(p.x(), p.y()), textureV(p.y(), p.z())));
    }
    const mesh = new TriangleMesh();
    mesh.setVertexes(vertexes, true, true, true, true);
    mesh.setTriangles(CUBE_TRIANGLES.map((t) => new Triangle(t[0], t[1], t[2])));
    mesh.initVertexColorsArray();
    for (let i = 0; i < 24; i++) {
        mesh.getVertexColors()![i] = (mesh.getVertexPositions()![i]! + 1) / 2;
    }
    mesh.calculateNormals();
    mesh.setMaterialRanges([
        [4, 0],
        [8, 1],
        [12, 2],
    ]);
    return mesh;
}

function vertexOf(mesh: TriangleMesh, triangle: number, corner: number): Vector3Dd {
    const i = mesh.getTriangleIndexes()![3 * triangle + corner]!;
    const p = mesh.getVertexPositions()!;
    return new Vector3Dd(p[3 * i]!, p[3 * i + 1]!, p[3 * i + 2]!);
}

function normalOf(mesh: TriangleMesh, triangle: number): Vector3Dd {
    const a = vertexOf(mesh, triangle, 0);
    return vertexOf(mesh, triangle, 1)
        .subtract(a)
        .crossProduct(vertexOf(mesh, triangle, 2).subtract(a));
}

function areaOf(mesh: TriangleMesh): number {
    let area = 0;
    for (let i = 0; i < mesh.getNumTriangles(); i++) {
        area += normalOf(mesh, i).length() / 2;
    }
    return area;
}

function expectAttributesToFollowThePositions(mesh: TriangleMesh): void {
    const n = mesh.getNumVertices();
    const p = mesh.getVertexPositions()!;
    expect(mesh.getVertexUvs()).toHaveLength(2 * n);
    expect(mesh.getVertexColors()).toHaveLength(3 * n);
    for (let i = 0; i < n; i++) {
        expect(mesh.getVertexUvs()![2 * i]).toBeCloseTo(textureU(p[3 * i]!, p[3 * i + 1]!), 9);
        expect(mesh.getVertexUvs()![2 * i + 1]).toBeCloseTo(textureV(p[3 * i + 1]!, p[3 * i + 2]!), 9);
        for (let k = 0; k < 3; k++) {
            expect(2 * mesh.getVertexColors()![3 * i + k]! - 1).toBeCloseTo(p[3 * i + k]!, 9);
        }
    }
}

// Operations of TriangleMesh which remove or cut triangles.
describe("TriangleMeshEditionTest", () => {
    it.each([
        // Plane, and area of the cube at the side opposite to its normal
        [0, 0, 1, 0, 12],
        [0, 0, 1, -0.5, 16],
        [0, 2, 0, 1, 8],
        // Faces on the plane: only the one with its normal is removed
        [1, 0, 0, -1, 20],
        [1, 0, 0, 1, 4],
        [1, 0, 0, 2, 0],
        [1, 0, 0, -2, 24],
        [1, 1, 0, 0, 12],
    ])("given a cube when sliced with %d %d %d %d then the area is %d", (a, b, c, d, expectedArea) => {
        // 1. Arrange
        const mesh = buildCube();

        // Action
        mesh.slice(new InfinitePlane(a, b, c, d));

        // Assert
        expect(areaOf(mesh)).toBeCloseTo(expectedArea, 9);
    });

    it.each([
        [1, 2, 3, 0.3],
        [-1, 0.2, 0.1, 0.7],
        [0.3, -0.3, 1, -0.1],
        [1, 1, 1, 1],
        [1, -1, 1, 0],
        [1, 1, 0, 0],
    ])("given a cube when sliced with %d %d %d %d and its opposite then the parts complete it", (a, b, c, d) => {
        // 1. Arrange
        const inside = buildCube();
        const outside = buildCube();
        const plane = new InfinitePlane(a, b, c, d);

        // Action
        inside.slice(plane);
        outside.slice(new InfinitePlane(-a, -b, -c, -d));

        // Assert
        expect(areaOf(inside) + areaOf(outside)).toBeCloseTo(24, 9);
        for (let i = 0; i < inside.getNumTriangles(); i++) {
            const corners = [vertexOf(inside, i, 0), vertexOf(inside, i, 1), vertexOf(inside, i, 2)] as const;
            const center = corners[0].add(corners[1]).add(corners[2]);
            expect(normalOf(inside, i).dotProduct(center)).toBeGreaterThan(0);
            for (const corner of corners) {
                expect(plane.pointDistance(corner)).toBeLessThan(1e-9);
            }
        }
        expectAttributesToFollowThePositions(inside);
        expectAttributesToFollowThePositions(outside);
        expect(inside.getVertexNormals()).toHaveLength(3 * inside.getNumVertices());
        expect(inside.getVertexTangents()).toBeNull();
        expect(inside.getVertexBinormals()).toBeNull();
    });

    it("given a mesh with materials when sliced then each triangle keeps its material", () => {
        // 1. Arrange
        const mesh = buildCube();

        // Action
        mesh.slice(new InfinitePlane(1, 2, 3, 0.3));

        // Assert
        const ranges = mesh.getMaterialRanges()!;
        expect(ranges).toHaveLength(3);
        expect(ranges[2]![0]).toBe(mesh.getNumTriangles());
        for (let i = 0; i < mesh.getNumTriangles(); i++) {
            const range = ranges.find((r) => i < r[0]!)!;
            const n = normalOf(mesh, i).normalized();
            // Materials 0, 1 and 2 are for the faces along z, y and x
            expect(Math.abs([n.z(), n.y(), n.x()][range[1]!]!)).toBeCloseTo(1, 9);
        }
    });

    it("given unused vertices and wrong triangles when compacted then only the others are left", () => {
        // 1. Arrange
        const mesh = buildCube();
        mesh.getVertexSelections()[7] = true;
        const normals = Array.from(mesh.getVertexNormals()!);
        const triangleNormals = Array.from(mesh.getTriangleNormals()!);
        // Only the triangles without the vertex 0 are left, and one is wrong
        CUBE_TRIANGLES.forEach((triangle, i) => {
            triangle.forEach((vertex, k) => {
                if (vertex === 0 || (i === 1 && k === 1)) {
                    mesh.getTriangleIndexes()![3 * i + k] = i === 0 ? -1 : 100;
                }
            });
        });

        // Action
        mesh.compact();

        // Assert
        expect(mesh.getNumVertices()).toBe(7);
        expect(mesh.getNumTriangles()).toBe(8);
        expectAttributesToFollowThePositions(mesh);
        expect(Array.from(mesh.getVertexNormals()!)).toEqual(normals.slice(3));
        expect(Array.from(mesh.getTriangleNormals()!.slice(0, 6))).toEqual(triangleNormals.slice(6, 12));
        expect(mesh.getVertexSelections()).toEqual([false, false, false, false, false, false, true]);
        expect(mesh.getMaterialRanges()).toEqual([
            [2, 0],
            [5, 1],
            [8, 2],
        ]);
    });

    it("given a selected vertex when removed then its triangles are removed", () => {
        // 1. Arrange
        const mesh = buildCube();
        mesh.getVertexSelections()[7] = true;

        // Action
        mesh.removeSelectedVertices();

        // Assert
        expect(mesh.getNumVertices()).toBe(7);
        expect(mesh.getNumTriangles()).toBe(9);
        expect(mesh.getVertexNormals()).toHaveLength(21);
        expectAttributesToFollowThePositions(mesh);
    });
});
