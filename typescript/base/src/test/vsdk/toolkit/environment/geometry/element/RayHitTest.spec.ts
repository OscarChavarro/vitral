// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/element/RayHitTest.cpp
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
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

const buildGroupOfSixtyMeshes = (prepareMeshes: boolean): TriangleMeshGroup => {
    const group = new TriangleMeshGroup();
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
        if (prepareMeshes) mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);
        group.addMesh(mesh);
    }
    return group;
};

describe("RayHitTest", () => {
    // The identity of a hit (P1 of the shared memory plan): the hit carries its
    // triangle, so two queries over one mesh never see each other's result.
    it("CarriesTheHitPrimitive", () => {
        // 1. Arrange
        const mesh = new TriangleMesh();
        const positions: number[] = [];
        const indexes: number[] = [];
        buildGrid(10, positions, indexes);
        assignMeshArrays(mesh, positions, indexes);
        mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);
        const fresh = new RayHit();
        const first = new Ray(new Vector3Dd(0.31, -0.27, 2), new Vector3Dd(0, 0, -1));
        const second = new Ray(new Vector3Dd(-0.83, 0.71, 2), new Vector3Dd(0, 0, -1));
        const miss = new Ray(new Vector3Dd(50, 50, 2), new Vector3Dd(0, 0, -1));
        const firstHit = new RayHit();
        const secondHit = new RayHit();
        const again = new RayHit();
        const copy = new RayHit();

        // Action
        const foundFirst = mesh.doIntersectionFirstHit(first, firstHit);
        const foundSecond = mesh.doIntersectionFirstHit(second, secondHit);
        const foundAgain = mesh.doIntersectionFirstHit(first, again);

        // Assert
        expect(fresh.getMeshIndex()).toBe(-1);
        expect(fresh.getTriangleIndex()).toBe(-1);
        expect(foundFirst).toBe(true);
        expect(foundSecond).toBe(true);
        expect(firstHit.getTriangleIndex()).toBeGreaterThanOrEqual(0);
        expect(secondHit.getTriangleIndex()).toBeGreaterThanOrEqual(0);
        expect(firstHit.getTriangleIndex()).not.toBe(secondHit.getTriangleIndex());
        expect(firstHit.getMeshIndex(), "a mesh is not a group member").toBe(-1);
        // The second query left the first result as it was
        expect(foundAgain).toBe(true);
        expect(again.getTriangleIndex()).toBe(firstHit.getTriangleIndex());

        // Action
        copy.clone(firstHit);

        // Assert
        expect(copy.getTriangleIndex()).toBe(firstHit.getTriangleIndex());

        // Action
        copy.resetForDistanceOnly();
        again.clear();
        const isHit = mesh.doIntersectionFirstHit(miss, firstHit);

        // Assert
        expect(copy.getTriangleIndex()).toBe(-1);
        expect(again.getTriangleIndex()).toBe(-1);
        expect(isHit).toBe(false);
        expect(firstHit.getTriangleIndex()).toBe(-1);
    });

    // P1b of the shared memory plan: with the primitive of the first-hit query
    // in the RayHit, doExtraInformation tests only that triangle of that mesh
    // and gives the data of the full search, bit for bit; a primitive it can
    // not use (out of range) makes it search again.
    it("KnownPrimitiveGivesTheSameSurfaceData", () => {
        // 1. Arrange
        const group = buildGroupOfSixtyMeshes(true);
        group.prepareAccelerationStructures(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);
        const random = new TriangleAccelerationTestRandom(11);
        let hits = 0;

        for (let k = 0; k < 2000; k++) {
            const ray = randomRay(random, k);
            const first = new RayHit();
            if (!group.doIntersectionFirstHit(ray, first)) continue;
            const t = first.getRay()!.getT();

            // Action
            const searched = new RayHit();
            group.doExtraInformation(ray, t, searched);
            const known = new RayHit();
            known.setMeshIndex(first.getMeshIndex());
            known.setTriangleIndex(first.getTriangleIndex());
            group.doExtraInformation(ray, t, known);
            const unusable = new RayHit();
            unusable.setMeshIndex(first.getMeshIndex());
            unusable.setTriangleIndex(1000000);
            group.doExtraInformation(ray, t, unusable);

            // Assert
            expect(first.getRay() !== null).toBe(true);
            expect(searched.getRay() !== null, "ray " + k).toBe(true);
            hits++;
            for (const other of [known, unusable]) {
                expect(other.getRay() !== null, "ray " + k).toBe(true);
                expect(other.getMeshIndex(), "ray " + k).toBe(searched.getMeshIndex());
                expect(other.getTriangleIndex(), "ray " + k).toBe(searched.getTriangleIndex());
                expect(other.getRay()!.getT(), "ray " + k).toBe(searched.getRay()!.getT());
                expectVectorEq(searched.getPoint(), other.getPoint(), "ray " + k);
                expectVectorEq(searched.getNormal(), other.getNormal(), "ray " + k);
                expectVectorEq(searched.getTangent(), other.getTangent(), "ray " + k);
                expect(other.getU(), "ray " + k).toBe(searched.getU());
                expect(other.getV(), "ray " + k).toBe(searched.getV());
                expect(other.getMaterialIndex(), "ray " + k).toBe(searched.getMaterialIndex());
            }
            expect(searched.getMeshIndex(), "ray " + k).toBe(first.getMeshIndex());
            expect(searched.getTriangleIndex(), "ray " + k).toBe(first.getTriangleIndex());
        }

        // Assert
        expect(hits).toBeGreaterThan(300);
    }, 120_000);
});
