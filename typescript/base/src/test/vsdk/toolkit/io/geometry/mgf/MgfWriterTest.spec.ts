import { beforeEach, describe, expect, it } from "vitest";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { MgfMaterialConverter } from "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.js";
import { MgfMaterialDefinition } from "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.js";
import { MgfWriter } from "vsdk/toolkit/io/geometry/mgf/MgfWriter.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { expectNear, expectThrow } from "../../../GTestAssertions.js";
import { MgfReaderTestSupport } from "./MgfReaderTestSupport.js";

const BLACK = new ColorRgb(0.0, 0.0, 0.0);
const GRAY = new ColorRgb(0.5, 0.5, 0.5);
const SQUARE = new ArrayList<Vector3Dd>([
    new Vector3Dd(0.0, 0.0, 0.0),
    new Vector3Dd(2.0, 0.0, 0.0),
    new Vector3Dd(2.0, 2.0, 0.0),
    new Vector3Dd(0.0, 2.0, 0.0),
]);

function expectColor(color: number[], expected: ColorRgb): void {
    const tolerance = 2.0e-6 * Math.max(1.0, expected.getR() + expected.getG() + expected.getB());
    expectNear(expected.getR(), color[0]!, tolerance);
    expectNear(expected.getG(), color[1]!, tolerance);
    expectNear(expected.getB(), color[2]!, tolerance);
}

/** What MgfWriter writes is what MgfReader gives back */
describe("MgfWriterTest", () => {
    let file: ByteArrayOutputStream;
    let writer: MgfWriter;

    beforeEach(() => {
        file = new ByteArrayOutputStream();
        writer = new MgfWriter(new FilePersistenceElement(file));
    });

    function text(): string {
        return file.toString("us-ascii");
    }

    it("given_facesInObjects_when_readBack_then_theyAreTheSame", () => {
        // 1. Arrange
        const wall = new ArrayList<Vector3Dd>([
            new Vector3Dd(0.0, 2.0, 0.0),
            new Vector3Dd(2.0, 2.0, 0.0),
            new Vector3Dd(-0.0000001, 2.0, 3.123456),
        ]);

        // 2. Action
        writer.writeComment("Two objects\nwith one material");
        writer.defineMaterial("gray", GRAY, BLACK);
        writer.defineMaterial("white", new ColorRgb(0.9, 0.9, 0.9), BLACK);
        writer.beginObject("room-1");
        writer.writeFace("gray", SQUARE);
        writer.writeFace("white", wall);
        writer.endObject();
        writer.beginObject("room-2");
        writer.writeFace("gray", wall);
        writer.endObject();
        const scene = MgfReaderTestSupport.read(text());

        // 3. Assert
        expect(scene.faces).toHaveLength(3);
        const points = scene.facePoints(scene.faces[0]!);
        expect(points).toHaveLength(SQUARE.size());
        for (let i = 0; i < points.length; i++) {
            expect(points[i]!.subtract(SQUARE.get(i)).length()).toBeLessThan(1.0e-9);
        }
        expectNear(1.0, scene.faceNormal(scene.faces[0]!).z(), 1.0e-9);
        expectNear(4.0 + 2.0 * 3.123456, scene.totalArea(), 1.0e-5);
        expect(scene.faces.some((face) => face.withBackFace)).toBe(false);
        expect(scene.faces.map((face) => scene.materials[face.material]!.name)).toEqual(["gray", "white", "gray"]);
        expect(scene.keptSurfaceNames[0]).toBe("room-1");
        expect(scene.keptSurfaceNames.at(-1)).toBe("room-2");
        expect(scene.openedObjects).toBe(2);
        expect(scene.closedObjects).toBe(2);
        // The corners that are in the same place are one vertex
        expect(
            text()
                .split("\n")
                .filter((line) => line.startsWith("v ")),
        ).toHaveLength(5);
    });

    it("given_colors_when_readBack_then_theyAreTheSameWithoutWarnings", () => {
        // 1. Arrange: also the corners of the gamut, where rounding can go out of it
        const colors = [
            GRAY,
            BLACK,
            new ColorRgb(0.9, 0.9, 0.9),
            new ColorRgb(0.8, 0.0, 0.0),
            new ColorRgb(0.0, 0.7, 0.0),
            new ColorRgb(0.0, 0.0, 0.9),
            new ColorRgb(0.6, 0.43, 0.26),
            new ColorRgb(0.9, 0.9, 0.0),
            new ColorRgb(0.0, 0.3, 0.3),
        ];

        // 2. Action
        for (let i = 0; i < colors.length; i++) {
            writer.defineMaterial("surface" + i, colors[i]!, BLACK);
            writer.writeFace("surface" + i, SQUARE);
            writer.defineMaterial("light" + i, BLACK, colors[i]!.multiply(1000.0));
            writer.writeFace("light" + i, SQUARE);
        }
        const scene = MgfReaderTestSupport.read(text());

        // 3. Assert
        expect(scene.materials).toHaveLength(2 * colors.length);
        const warnings: string[] = [];
        for (let i = 0; i < colors.length; i++) {
            const surface = scene.materials[2 * i]!;
            const light = scene.materials[2 * i + 1]!;
            expect(surface.sided).toBe(true);
            expect(surface.hasEmission).toBe(false);
            expect(light.hasReflection).toBe(false);
            expectColor(surface.reflectionDiffuse, colors[i]!);
            expectColor(light.emissionDiffuse, colors[i]!.multiply(1000.0));
            for (const record of [surface, light]) {
                new MgfMaterialConverter().convert(new MgfMaterialDefinition(record.name, record.mgf, true), {
                    warning: (message) => warnings.push(message),
                });
            }
        }
        expect(warnings).toEqual([]);
    });

    it("given_whatMgfCannotHave_when_written_then_isRefused", () => {
        writer.defineMaterial("gray", GRAY, BLACK);
        const length = file.size();

        expectThrow(IllegalArgumentException, () => writer.defineMaterial("gray", GRAY, BLACK));
        expectThrow(IllegalArgumentException, () => writer.defineMaterial("two words", GRAY, BLACK));
        expectThrow(IllegalArgumentException, () =>
            writer.defineMaterial("mirror", new ColorRgb(1.0, 1.0, 1.0), BLACK),
        );
        expectThrow(IllegalArgumentException, () => writer.defineMaterial("lamp", GRAY, new ColorRgb(-1.0, 0.0, 0.0)));
        expectThrow(IllegalArgumentException, () => writer.beginObject(""));
        expectThrow(IllegalArgumentException, () => writer.writeFace("other", SQUARE));
        expectThrow(IllegalArgumentException, () => writer.writeFace("gray", SQUARE.subList(0, 2)));
        expectThrow(IllegalArgumentException, () =>
            writer.writeFace(
                "gray",
                new ArrayList<Vector3Dd>([SQUARE.get(0), SQUARE.get(1), new Vector3Dd(NaN, 0.0, 0.0)]),
            ),
        );
        expectThrow(IllegalStateException, () => writer.endObject());
        expect(file.size()).toBe(length);
    });
});
