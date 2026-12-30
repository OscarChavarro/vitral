// Port of cpp/base/src/test/vsdk/toolkit/processing/BezierPatchTessellatorTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectGt, expectLt, expectNe } from "../GTestAssertions.js";
import { TessellationMeshCheck } from "./TessellationMeshCheck.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { BezierPatchSubdivision } from "vsdk/toolkit/environment/geometry/surface/BezierPatchSubdivision.js";
import { SubdividedBezierPatch } from "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.js";
import { BezierPatchTessellator } from "vsdk/toolkit/processing/BezierPatchTessellator.js";

describe("BezierPatchTessellatorTest", () => {
    // The patch mesh samples the Bezier surface and faces its u x v side.
    it("VerticesLieOnTheBezierSurface", () => {
        // 1. Arrange
        const net: Vector3Dd[][] = [];
        for (let i = 0; i < 4; i++) {
            net.push([]);
            for (let j = 0; j < 4; j++) {
                net[i]!.push(new Vector3Dd(i, j, (i === 1 || i === 2) && (j === 1 || j === 2) ? 0.6 : 0.2 * i));
            }
        }
        const patch = new SubdividedBezierPatch(BezierPatchSubdivision.UniformGrid, 4, 4, 0.0, net);

        // Action
        const mesh = BezierPatchTessellator.tessellate(patch, 6, 9);

        // Assert
        const uvs = mesh!.getVertexUvs()!;
        const faceNormals = mesh!.getTriangleNormals()!;
        const indices = mesh!.getTriangleIndexes()!;
        expectNe(null, mesh);
        expectEq(7 * 10, mesh!.getNumVertices());
        expectEq(2 * 6 * 9, mesh!.getNumTriangles());

        for (let v = 0; v < mesh!.getNumVertices(); v++) {
            // 1. Arrange
            const expected = patch.evaluate(uvs[v * 2]!, uvs[v * 2 + 1]!);

            // Action
            const vertex = TessellationMeshCheck.vertex(mesh!, v);

            // Assert
            expectLt(vertex.subtract(expected).length(), 1e-12);
        }

        for (let t = 0; t < mesh!.getNumTriangles(); t++) {
            // 1. Arrange
            let u = 0;
            let v = 0;
            for (let k = 0; k < 3; k++) {
                u += uvs[indices[t * 3 + k]! * 2]! / 3.0;
                v += uvs[indices[t * 3 + k]! * 2 + 1]! / 3.0;
            }
            const n = new Vector3Dd(faceNormals[t * 3]!, faceNormals[t * 3 + 1]!, faceNormals[t * 3 + 2]!);

            // Action
            const surfaceNormal = BezierPatchTessellator.surfaceNormal(patch, u, v);

            // Assert
            expectGt(n.dotProduct(surfaceNormal), 0.9, String(t));
        }

        // Action
        // The vertex normals are S_u x S_v, here +z at the center of the flat-sided net.
        const center = BezierPatchTessellator.surfaceNormal(patch, 0.5, 0.5);
        const firstMesh = BezierPatchTessellator.tessellate(patch, 0, 3);
        const secondMesh = BezierPatchTessellator.tessellate(patch, 3, BezierPatchTessellator.MAXIMUM_STEPS + 1);

        // Assert
        expectGt(center.z(), 0.9);
        expectEq(null, firstMesh);
        expectEq(null, secondMesh);
    });
});
