import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { VoxelVolume } from "vsdk/toolkit/environment/geometry/volume/VoxelVolume.js";

// Relation between the voxels and the points of the cube from -1 to 1.
describe("VoxelVolumePositionTest", () => {
    it.each([0.01, 0.25, 0.5, 0.75, 0.99])("given the fraction %d of a voxel when asked then has its indices", (f) => {
        // 1. Arrange
        const volume = new VoxelVolume();
        volume.init(7, 5, 3);

        for (let i = 0; i < 3; i++) {
            // Action
            const x = volume.getNearestIFromX((2 * (i + 4 + f)) / 7 - 1);
            const y = volume.getNearestJFromY((2 * (i + 2 + f)) / 5 - 1);
            const z = volume.getNearestKFromZ((2 * (i + f)) / 3 - 1);

            // Assert
            expect([x, y, z]).toEqual([i + 4, i + 2, i]);
        }
    });

    it("given the center of a voxel when written and read then it is that voxel", () => {
        // 1. Arrange
        const volume = new VoxelVolume();
        volume.init(11, 13, 9);

        for (let i = 0; i < 11; i++) {
            for (let j = 0; j < 13; j++) {
                for (let k = 0; k < 9; k++) {
                    const center = volume.getVoxelPosition(i, j, k);
                    const value = 1 + ((i + 11 * (j + 13 * k)) % 255);

                    // Action
                    volume.putVoxelAtPosition(center, value);

                    // Assert
                    expect(volume.getVoxel(i, j, k)).toBe(value);
                    expect(volume.getVoxelAtPosition(center)).toBe(value);
                    expect(volume.getVoxelAtPosition(center.x(), center.y(), center.z())).toBe(value);
                }
            }
        }
    });

    it("given the ends of the cube when read then belong to its first and last voxels", () => {
        // 1. Arrange
        const volume = new VoxelVolume();
        volume.init(4, 4, 4);
        volume.putVoxel(0, 0, 0, 10);
        volume.putVoxel(3, 3, 3, 20);

        // Action
        const first = volume.getVoxelAtPosition(-1, -1, -1);
        const last = volume.getVoxelAtPosition(new Vector3Dd(1, 1, 1));
        const outside = volume.getVoxelAtPosition(new Vector3Dd(1.001, 1, 1));

        // Assert
        expect([first, last, outside]).toEqual([10, 20, 0]);
    });
});
