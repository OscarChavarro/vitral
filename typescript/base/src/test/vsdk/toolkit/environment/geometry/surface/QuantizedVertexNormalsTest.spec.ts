// Port of java/base/src/test/vsdk/toolkit/environment/geometry/surface/QuantizedVertexNormalsTest.java
import { describe, expect, it } from "vitest";
import { QuantizedVertexNormals } from "vsdk/toolkit/environment/geometry/surface/QuantizedVertexNormals.js";

describe("QuantizedVertexNormalsTest", () => {
    it("given_theTable_when_read_then_eachNormalHasLengthOneAndIsDifferent", () => {
        for (let i = 0; i < QuantizedVertexNormals.COUNT; i++) {
            const normal = QuantizedVertexNormals.get(i);
            expect(Math.abs(normal.length() - 1.0)).toBeLessThanOrEqual(2.0e-6);
            for (let j = 0; j < i; j++) {
                expect(normal.dotProduct(QuantizedVertexNormals.get(j))).toBeLessThan(0.999);
            }
        }
    });

    it("given_indexesOfTheFiles_when_read_then_theyHaveTheirDirections", () => {
        // The direction up, the first one and the last one
        expect(QuantizedVertexNormals.get(5).z()).toBe(1.0);
        expect(QuantizedVertexNormals.get(0).x()).toBe(-0.525731);
        expect(QuantizedVertexNormals.get(161).y()).toBe(-0.587785);
    });
});
