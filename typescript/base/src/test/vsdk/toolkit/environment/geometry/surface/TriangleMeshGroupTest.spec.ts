// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroupTest.cpp
import { describe, expect, it } from "vitest";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { TriangleMeshAccelerationMethod } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import { TriangleMeshGroup } from "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.js";
import {
    TriangleAccelerationTestRandom,
    buildSoup,
    buildGrid,
    randomRay,
    assignMeshArrays,
    expectVectorEq,
} from "../boundingVolumeHierarchy/TriangleAccelerationTestSupport.js";

// Many small meshes, as an OBJ file split in groups: the top level hierarchy
// must give the hit of the linear loop over the meshes (mesh, triangle,
// point, normal), including meshes sharing an edge.
describe("TriangleMeshGroupTest", () => {
    it("MeshHierarchyHitsMatchLinearLoop", () => {
        // 1. Arrange
        const linear = new TriangleMeshGroup();
        const accelerated = new TriangleMeshGroup();
        for (let m = 0; m < 60; m++) {
            const positions: number[] = [];
            const indexes: number[] = [];
            if (m % 3 === 0) {
                buildGrid(4, positions, indexes);
                for (let i = 0; i < positions.length; i += 3) {
                    positions[i] = positions[i]! * 0.2 + (m % 6) * 0.3 - 0.9;
                    positions[i + 1] = positions[i + 1]! * 0.2 + Math.trunc(m / 6) * 0.2 - 0.9;
                }
            } else {
                buildSoup(40, positions, indexes);
            }
            const mesh = new TriangleMesh();
            assignMeshArrays(mesh, positions, indexes);
            // cpp `addMesh` stores a copy; TypeScript stores the reference, so
            // each group gets its own mesh object.
            linear.addMesh(mesh);
            accelerated.addMesh(mesh.clone() as TriangleMesh);
        }
        const preparedBounds: number[] = [0, 0, 0, 0, 0, 0];

        const random = new TriangleAccelerationTestRandom(5);
        let hits = 0;

        // Action
        accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);
        const preparedMinMax = accelerated.getPreparedMinMax(preparedBounds);

        // Assert
        const walked = accelerated.getMinMax();
        expect(accelerated.getMeshHierarchy() !== null).toBe(true);
        expect(linear.getMeshHierarchy() === null).toBe(true);
        expect(preparedMinMax).toBe(true);
        for (let i = 0; i < 6; i++) expect(preparedBounds[i], String(i)).toBe(walked[i]);

        for (let k = 0; k < 3000; k++) {
            // 1. Arrange
            const ray = randomRay(random, k);
            const hit0 = new RayHit();
            const hit1 = new RayHit();

            // Action
            const found0 = linear.doIntersectionFirstHit(ray, hit0);
            const found1 = accelerated.doIntersectionFirstHit(ray, hit1);

            // Assert
            expect(found1, "ray " + k).toBe(found0);
            // The identity of the hit travels in the hit, not in the group
            expect(hit1.getMeshIndex(), "ray " + k).toBe(hit0.getMeshIndex());
            expect(hit1.getTriangleIndex(), "ray " + k).toBe(hit0.getTriangleIndex());
            expect(hit0.getMeshIndex() >= 0, "ray " + k).toBe(found0);
            expect(hit0.getTriangleIndex() >= 0, "ray " + k).toBe(found0);
            if (found0) {
                hits++;
                expectVectorEq(hit0.getPoint(), hit1.getPoint(), "ray " + k);
                expectVectorEq(hit0.getNormal(), hit1.getNormal(), "ray " + k);
            }
        }

        // Action
        accelerated.addMesh(new TriangleMesh()); // drops the top level

        // Assert
        expect(hits).toBeGreaterThan(300);
        expect(accelerated.getMeshHierarchy() === null).toBe(true);

        // Action
        accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod.BRUTE_FORCE);

        // Assert
        expect(accelerated.getMeshHierarchy() === null).toBe(true);
    }, 120_000);

    it("given negative coordinates when asking the box then it contains only the meshes", () => {
        // 1. Arrange
        const group = new TriangleMeshGroup();
        for (let i = 0; i < 2; i++) {
            const mesh = new TriangleMesh();
            mesh.initVertexPositionsArray(2);
            for (let k = 0; k < 6; k++) {
                mesh.getVertexPositions()![k] = -10 * i - 1 - k;
            }
            group.addMesh(mesh);
        }

        // Action
        const minMax = group.getMinMax();

        // Assert
        expect(minMax).toEqual([-14, -15, -16, -1, -2, -3]);
    });
});
