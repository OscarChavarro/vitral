import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Voxelization } from "vsdk/toolkit/environment/geometry/geometricProcessing/Voxelization.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import { VoxelVolume } from "vsdk/toolkit/environment/geometry/volume/VoxelVolume.js";

describe("VoxelizationTest", () => {
    it.each([
        [16, 16, 16],
        [32, 32, 3],
        [3, 32, 32],
        [32, 3, 32],
    ])(
        "given a volume of %i x %i x %i when a mesh is voxelized then every voxel it crosses is filled",
        (nx, ny, nz) => {
            // 1. Arrange
            // Quadrilateral z = 0.1 + 0.8*x, for x and y from -0.9 to 0.9
            const height = (x: number): number => 0.1 + 0.8 * x;
            const a = 0.9;
            const mesh = new TriangleMesh();
            mesh.initVertexPositionsArray(4);
            mesh.getVertexPositions()!.set([-a, -a, height(-a), a, -a, height(a), a, a, height(a), -a, a, height(-a)]);
            mesh.initTriangleArrays(2);
            mesh.getTriangleIndexes()!.set([0, 1, 2, 0, 2, 3]);
            const volume = new VoxelVolume();
            volume.init(nx, ny, nz);

            // Action
            Voxelization.doVoxelization(mesh, volume, Matrix4x4d.identityMatrix(), null);

            // Assert
            let missed = 0;
            for (let x = -0.89; x < a; x += 0.0173) {
                for (let y = -0.89; y < a; y += 0.0173) {
                    if (volume.getVoxelAtPosition(x, y, height(x)) === 0) {
                        missed++;
                    }
                }
            }
            expect(missed).toBe(0);
        },
    );
});
