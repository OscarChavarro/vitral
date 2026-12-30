// Port of java/base/src/test/vsdk/toolkit/render/TriangleArrayBuilderTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { TriangleArrayBuilder } from "vsdk/toolkit/render/TriangleArrayBuilder.js";

/**
Exercises the vertex arrays of tessellated surfaces (the tests of the C++
`OpenGL4MeshBuilderTest`, over the arrays the adapters build their meshes
from).
*/
describe("TriangleArrayBuilderTest", () => {
    it("given_boundingBox_when_characteristicSize_then_isItsLongestAbsoluteSide", () => {
        // Action and assert
        expect(TriangleArrayBuilder.characteristicSize(null)).toBe(1.0);
        expect(TriangleArrayBuilder.characteristicSize([4, -2, 5, -2, 1, 7])).toBe(6.0);
    });

    it("given_doubleSidedTriangle_when_builtTwice_then_backSidesReverseWindingEachTime", () => {
        // 1. Arrange
        const builder = new TriangleArrayBuilder(2, true);
        const n = new Vector3Dd(0, 0, 1);

        builder.addTriangle(
            new Vector3Dd(0, 0, 0),
            n,
            0,
            0,
            new Vector3Dd(1, 0, 0),
            n,
            1,
            0,
            new Vector3Dd(0, 1, 0),
            n,
            0,
            1,
        );
        builder.setDoubleSided(true);

        // Action
        const first = builder.buildArrays();
        const second = builder.buildArrays();
        builder.setDoubleSided(false);
        const single = builder.buildArrays();

        // Assert
        expect(first.getVertexCount()).toBe(6);
        expect(second.getVertexCount()).toBe(6);
        expect(second.getFrontVertexCount()).toBe(3);
        for (let i = 0; i < 3; i++) {
            for (let c = 0; c < 3; c++) {
                expect(first.getPositions()[(3 + i) * 3 + c]).toBe(first.getPositions()[(2 - i) * 3 + c]);
                expect(first.getNormals()[(3 + i) * 3 + c]).toBe(-first.getNormals()[(2 - i) * 3 + c]!);
                expect(first.getTangents()![(3 + i) * 3 + c]).toBe(-first.getTangents()![(2 - i) * 3 + c]!);
            }
        }
        expect(single.getVertexCount()).toBe(3);
        expect(first.getCharacteristicSize()).toBe(2.0);
    });

    it("given_frustumsAndDisks_when_built_then_haveTheExpectedTriangles", () => {
        // 1. Arrange
        const builder = new TriangleArrayBuilder(1, false);

        builder.addFrustum(0, 1, 0, 1, 4); // Degenerate profile
        builder.addFrustum(0, 1, 1, 0, 4); // Cone: one triangle per slice
        builder.addFrustum(0, 1, 1, 1, 4); // Cylinder: two per slice
        builder.addDisk(0, 0, 1, true, 4);
        builder.addDisk(0, 0, 1, false, 4);
        builder.addDisk(0, 0.5, 1, true, 4);
        builder.addDisk(0, 0.5, 1, false, 4);

        // Action
        const arrays = builder.buildArrays();

        // Assert
        expect(arrays.getVertexCount()).toBe(108);
        expect(arrays.getFrontVertexCount()).toBe(arrays.getVertexCount());
        expect(arrays.getTangents()).toBeNull();
        expect(arrays.getBiNormals()).toBeNull();
        expect(arrays.getUvs()).toHaveLength(108 * 2);
    });

    it("given_disks_when_built_then_theWindingMatchesTheNormal", () => {
        for (let ring = 0; ring < 2; ring++) {
            for (let up = 0; up < 2; up++) {
                // 1. Arrange
                const builder = new TriangleArrayBuilder(1, true);

                builder.addDisk(2, ring === 1 ? 0.5 : 0, 1, up === 1, 8);

                // Action
                const arrays = builder.buildArrays();

                // Assert
                const p = arrays.getPositions();
                expect(arrays.getVertexCount()).toBeGreaterThan(0);
                for (let i = 0; i < arrays.getVertexCount(); i += 3) {
                    // Java computes the differences and the products in float
                    const ax = Math.fround(p[3 * (i + 1)]! - p[3 * i]!);
                    const ay = Math.fround(p[3 * (i + 1) + 1]! - p[3 * i + 1]!);
                    const bx = Math.fround(p[3 * (i + 2)]! - p[3 * i]!);
                    const by = Math.fround(p[3 * (i + 2) + 1]! - p[3 * i + 1]!);
                    expect((Math.fround(ax * by) - Math.fround(ay * bx)) * (up === 1 ? 1 : -1)).toBeGreaterThan(0);
                    expect(arrays.getNormals()[3 * i + 2]).toBe(up === 1 ? 1.0 : -1.0);
                }
            }
        }
    });

    it("given_geometryAddedAfterABuild_when_builtAgain_then_onlyTheFrontSidesAreKept", () => {
        // 1. Arrange
        const builder = new TriangleArrayBuilder(1, true);

        builder.setDoubleSided(true);
        builder.addDisk(0, 0, 1, true, 4);

        // Action
        const first = builder.buildArrays();
        builder.addDisk(1, 0, 1, true, 4);
        const second = builder.buildArrays();

        // Assert
        expect(first.getFrontVertexCount()).toBe(12);
        expect(first.getVertexCount()).toBe(24);
        expect(second.getFrontVertexCount()).toBe(24);
        expect(second.getVertexCount()).toBe(48);
    });

    it("given_frustumWithItsApexBelow_when_built_then_hasNoDegenerateTriangles", () => {
        // 1. Arrange
        const builder = new TriangleArrayBuilder(1, true);

        builder.addFrustum(0, 0, 1, 1, 8);

        // Action
        const arrays = builder.buildArrays();

        // Assert
        const q = arrays.getPositions();
        const m = arrays.getNormals();
        expect(arrays.getVertexCount()).toBe(24);
        for (let i = 0; i < arrays.getVertexCount(); i += 3) {
            const p: Vector3Dd[] = [];
            for (let k = 0; k < 3; k++) {
                p.push(new Vector3Dd(q[3 * (i + k)]!, q[3 * (i + k) + 1]!, q[3 * (i + k) + 2]!));
            }
            const cross = p[1]!.subtract(p[0]!).crossProduct(p[2]!.subtract(p[0]!));
            const normal = new Vector3Dd(m[3 * i]!, m[3 * i + 1]!, m[3 * i + 2]!);
            expect(cross.dotProduct(cross)).toBeGreaterThan(0);
            expect(cross.dotProduct(normal)).toBeGreaterThan(0);
        }
    });

    it("given_profilesOfZeroArea_when_built_then_produceNoSurface", () => {
        // 1. Arrange
        const builder = new TriangleArrayBuilder(1, true);

        builder.addFrustum(0, 0, 1, 0, 8);
        builder.addDisk(0, 0, 0, true, 8);
        builder.addDisk(0, 0.5, 0.5, false, 8);

        // Action
        const arrays = builder.buildArrays();

        // Assert
        expect(arrays.getVertexCount()).toBe(0);
    });
});
