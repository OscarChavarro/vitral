// Port of java/base/src/test/vsdk/toolkit/io/geometry/stepCad/writer/StepWriterTest.java
import { describe, expect, it } from "vitest";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { StepLengthUnit } from "vsdk/toolkit/io/geometry/stepCad/StepLengthUnit.js";
import { StepWriter } from "vsdk/toolkit/io/geometry/stepCad/writer/StepWriter.js";
import { _StepEntityBuffer } from "vsdk/toolkit/io/geometry/stepCad/writer/_StepEntityBuffer.js";
import { PrismFixtures } from "../../../../environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PrismFixtures.js";
import { StepSolidFixtures } from "../StepSolidFixtures.js";

const { box, count, frame, write } = StepSolidFixtures;

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

describe("StepWriterTest", () => {
    it("given_box_when_exporting_then_writesAnAp242Part21File", () => {
        // 1. Arrange
        const solid = box();

        // Action
        const text = write(solid, "it's a\\box", StepLengthUnit.METERS);

        // Assert
        expect(text.startsWith("ISO-10303-21;\nHEADER;\n")).toBe(true);
        expect(text.endsWith("ENDSEC;\nEND-ISO-10303-21;\n")).toBe(true);
        expect(text).toContain("FILE_NAME('it''s a\\\\box',");
        expect(text).toContain("AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF");
        expect(text).toContain("SI_UNIT($,.METRE.)");
        expect(text).toContain("ADVANCED_BREP_SHAPE_REPRESENTATION('it''s a\\\\box'");
        expect(text).toContain("PRODUCT('it''s a\\\\box'");
        expect(count(text, "MANIFOLD_SOLID_BREP(")).toBe(1);
        expect(count(text, "ADVANCED_FACE(")).toBe(6);
        expect(count(text, "FACE_OUTER_BOUND(")).toBe(6);
        expect(count(text, "FACE_BOUND(")).toBe(0);
        expect(count(text, "EDGE_CURVE(")).toBe(12);
        expect(count(text, "ORIENTED_EDGE(")).toBe(24);
        expect(count(text, "VERTEX_POINT(")).toBe(8);
    });

    it("given_frameWithAHole_when_exporting_then_writesItsInnerBounds", () => {
        // 1. Arrange
        const solid = frame();

        // Action
        const text = write(solid, "frame", StepLengthUnit.METERS);

        // Assert
        expect(count(text, "ADVANCED_FACE(")).toBe(10);
        expect(count(text, "FACE_BOUND(")).toBe(2);
        expect(count(text, "VERTEX_POINT(")).toBe(16);
    });

    it("given_eachUnit_when_exporting_then_declaresItAndScalesTheCoordinates", () => {
        for (const unit of StepLengthUnit.values()) {
            // 1. Arrange
            const solid = box();

            // Action
            const text = write(solid, "box", unit);

            // Assert
            expect(text, unit.name()).toContain("SI_UNIT(" + unit.getSiPrefix() + ",.METRE.)");
            expect(text, unit.name()).toContain(_StepEntityBuffer.fmt(3.0 * unit.getMetreScale()) + "))");
        }
    });

    it("given_noUnitOrName_when_exporting_then_usesMetresAndADefaultName", () => {
        // 1. Arrange
        const out = new ByteArrayOutputStream();

        // Action
        StepWriter.exportSolid(box(), out, " ");

        // Assert
        expect(out.toString()).toContain("SI_UNIT($,.METRE.)");
        expect(out.toString()).toContain("PRODUCT('VitralSolid'");
        expect(write(box(), null, StepLengthUnit.METERS)).toContain("PRODUCT('VitralSolid'");
    });

    it("given_missingArguments_when_exporting_then_throws", () => {
        // 1. Arrange
        const out = new ByteArrayOutputStream();

        // Action
        const noSolid = thrown(() => StepWriter.exportSolid(null, out, "x"));
        const noStream = thrown(() => StepWriter.exportSolid(box(), null, "x"));
        const noUnit = thrown(() => StepWriter.exportSolid(box(), out, "x", null));

        // Assert
        expect(noSolid).toBeInstanceOf(IllegalArgumentException);
        expect(noSolid.message).toContain("solid");
        expect(noStream).toBeInstanceOf(IllegalArgumentException);
        expect(noStream.message).toContain("outputStream");
        expect(noUnit).toBeInstanceOf(IllegalArgumentException);
        expect(noUnit.message).toContain("lengthUnit");
    });

    it("given_solidsWithoutVolume_when_exporting_then_throws", () => {
        // 1. Arrange
        const out = new ByteArrayOutputStream();
        const empty = new PolyhedralBoundedSolid();
        const flat = PrismFixtures.prism(
            [
                [0, 0],
                [2, 0],
                [2, 1],
                [0, 1],
            ],
            1e-13,
        );

        // Action
        const emptyError = thrown(() => StepWriter.exportSolid(empty, out, "x"));
        const flatError = thrown(() => StepWriter.exportSolid(flat, out, "x"));

        // Assert
        expect(emptyError).toBeInstanceOf(IllegalStateException);
        expect(emptyError.message).toContain("too few");
        expect(flatError).toBeInstanceOf(IllegalStateException);
        expect(out.size()).toBe(0);
    });
});
