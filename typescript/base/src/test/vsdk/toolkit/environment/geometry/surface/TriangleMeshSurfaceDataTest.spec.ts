import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Triangle } from "vsdk/toolkit/environment/geometry/element/Triangle.js";
import { Vertex } from "vsdk/toolkit/environment/geometry/element/Vertex.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";

// Row of unit triangles on the plane z = 0: the i-th has the corner (i, 0)
function buildRow(numTriangles: number): TriangleMesh {
    const vertexes: Vertex[] = [];
    const triangles: Triangle[] = [];
    for (let i = 0; i < numTriangles; i++) {
        vertexes.push(new Vertex(new Vector3Dd(i, 0, 0)));
        vertexes.push(new Vertex(new Vector3Dd(i + 1, 0, 0)));
        vertexes.push(new Vertex(new Vector3Dd(i, 1, 0)));
        triangles.push(new Triangle(3 * i, 3 * i + 1, 3 * i + 2));
    }
    const mesh = new TriangleMesh();
    mesh.setVertexes(vertexes, false, false, false, false);
    mesh.setTriangles(triangles);
    return mesh;
}

// Vertex attributes of TriangleMesh, and data of the surface at a ray hit.
describe("TriangleMeshSurfaceDataTest", () => {
    it.each([
        // Second and third vertexes of the triangle: the first one is the origin
        [1, 0, 0, 0, 1, 0],
        [0, 1, 0, 0, 0, 1],
        [0, 0, 1, 1, 0, 0],
        [1, 1, -1, 0, 1, -1],
        [0, 2, -2, 3, 1, -1],
        [1, 2, 3, -2, 1, 1],
    ])("given the triangle %d %d %d, %d %d %d when hit then its vertex data is interpolated", (...c) => {
        // 1. Arrange
        const p1 = new Vector3Dd(c[0], c[1], c[2]);
        const p2 = new Vector3Dd(c[3], c[4], c[5]);
        const n0 = p1.crossProduct(p2).normalized();
        const n1 = n0.add(p1.multiply(0.1)).normalized();
        const n2 = n0.add(p2.multiply(0.1)).normalized();
        const target = p1.multiply(0.5).add(p2.multiply(0.2));
        const normal = n0.multiply(0.3).add(n1.multiply(0.5)).add(n2.multiply(0.2)).normalized();
        const mesh = new TriangleMesh();
        mesh.setVertexes(
            [new Vertex(new Vector3Dd(), n0, 10, 100), new Vertex(p1, n1, 20, 100), new Vertex(p2, n2, 10, 200)],
            true,
            false,
            false,
            true,
        );
        mesh.setTriangles([new Triangle(0, 1, 2)]);
        const front = new RayHit();
        const back = new RayHit();

        // Action
        const frontHit = mesh.doIntersectionFirstHit(new Ray(target.add(n0.multiply(3)), n0.multiply(-1)), front);
        const backHit = mesh.doIntersectionFirstHit(new Ray(target.subtract(n0.multiply(3)), n0), back);

        // Assert
        expect(frontHit).toBe(true);
        expect(backHit).toBe(true);
        for (const hit of [front, back]) {
            expect(hit.getU()).toBeCloseTo(15, 9);
            expect(hit.getV()).toBeCloseTo(120, 9);
        }
        expect(front.getNormal().subtract(normal).length()).toBeLessThan(1e-9);
        expect(back.getNormal().add(normal).length()).toBeLessThan(1e-9);
    });

    it("given a mesh with ranges when hit then it gives the material and texture of the range", () => {
        // 1. Arrange
        const mesh = buildRow(5);
        const materials = [new SimpleMaterial(), new SimpleMaterial(), new SimpleMaterial()];
        const textures = [new RGBImageUncompressed(), new RGBImageUncompressed()];
        mesh.setMaterials(materials);
        mesh.setMaterialRanges([
            [1, 2],
            [3, 0],
            [4, 1],
        ]);
        mesh.setTextures(textures);
        // 0 is for triangles without texture
        mesh.setTextureRanges([
            [2, 2],
            [3, 0],
            [4, 1],
        ]);

        // Action
        const hits = [0, 1, 2, 3, 4].map((i) => {
            const hit = new RayHit();
            mesh.doIntersectionFirstHit(new Ray(new Vector3Dd(i + 0.25, 0.25, 5), new Vector3Dd(0, 0, -1)), hit);
            return hit;
        });

        // Assert
        expect(hits.map((hit) => hit.getMaterialIndex())).toEqual([2, 0, 0, 1, 0]);
        expect(
            hits.map((hit) => textures.findIndex((t) => t === mesh.getTextureOfTriangle(hit.getTriangleIndex()))),
        ).toEqual([1, 1, -1, 0, -1]);
    });

    it("given only positions when a vertex is set then the other attributes are ignored", () => {
        // 1. Arrange
        const mesh = buildRow(1);
        const out = new Vertex(new Vector3Dd(), new Vector3Dd(0, 1, 0), 7, 8);

        // Action
        mesh.setVertexAt(1, new Vertex(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1), 5, 6));
        mesh.getVertexAt(1, out);

        // Assert
        expect(out.getPosition()).toEqual(new Vector3Dd(1, 2, 3));
        expect(out.getNormal()).toEqual(new Vector3Dd(0, 1, 0));
        expect(out.getU()).toBe(7);
        expect(out.getV()).toBe(8);
    });
});
