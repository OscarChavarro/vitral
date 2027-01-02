import { describe, expect, it } from "vitest";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { MgfColor } from "vsdk/toolkit/io/geometry/mgf/MgfColor.js";
import { MgfError } from "vsdk/toolkit/io/geometry/mgf/MgfError.js";
import { MgfIncludeResolver } from "vsdk/toolkit/io/geometry/mgf/MgfIncludeResolver.js";
import { MgfMaterialConverter } from "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.js";
import { MgfMaterialDefinition } from "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.js";
import { MgfReader } from "vsdk/toolkit/io/geometry/mgf/MgfReader.js";
import { MgfReaderConfiguration } from "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.js";
import { MgfReaderTestSupport, MgfSceneRecord } from "./MgfReaderTestSupport.js";
import { PersistenceElement } from "vsdk/toolkit/io/PersistenceElement.js";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

/**
What the MGF reader does with wrong input, and the entity forms that the
specification tests (MgfReaderSpecificationTest) do not use: the status of
each wrong line, faces that are skipped, contexts without a name, rotations,
nested mirrors, objects left open and included files.
*/
// Named contexts for the wrong lines: three vertices of a triangle, one that
// makes a crossed quadrilateral, two with and without normal, a color, a material
const CONTEXTS =
    "v a =\n p 0 0 0\nv b =\n p 1 0 0\nv c =\n p 0 1 0\nv d =\n p 2 3 0\n" +
    "v z =\n p 0 0 0\n n 0 0 1\nv y =\n p 0 0 1\n" +
    "c r =\n cxy .6 .3\nm m =\n";

const PLANES = [
    [0, 1],
    [1, 2],
    [2, 0],
];

class FilesInMemory extends MgfIncludeResolver {
    override open(name: string): PersistenceElement | null {
        const text =
            name === "good.mgf" ? "f a b c\n" : name === "bad.mgf" ? "p 1\n" : name === "close.mgf" ? "xf\n" : null;
        return text === null ? null : ofText(text);
    }
}

function ofText(text: string): PersistenceElement {
    return FilePersistenceElement.ofBytes(Uint8Array.from(text, (c) => c.charCodeAt(0)));
}

function statusOf(text: string, record: MgfSceneRecord, configuration = new MgfReaderConfiguration()): number {
    return MgfReader.read(ofText(text), "scene.mgf", new FilesInMemory(), configuration, record);
}

function read(text: string): MgfSceneRecord {
    const scene = new MgfSceneRecord();
    expect(statusOf(text, scene)).toBe(MgfError.MGF_OK);
    return scene;
}

function expectPoint(p: Vector3Dd, x: number, y: number, z: number): void {
    expect(Math.abs(p.x() - x)).toBeLessThanOrEqual(1e-9);
    expect(Math.abs(p.y() - y)).toBeLessThanOrEqual(1e-9);
    expect(Math.abs(p.z() - z)).toBeLessThanOrEqual(1e-9);
}

/** A face with the given corners on the plane of two axes (0: x, 1: y, 2: z), right handed */
function polygonOn(first: number, second: number, corners: number[][]): string {
    const text = new StringBuilder();
    const face = new StringBuilder("f");
    for (let i = 0; i < corners.length; i++) {
        const p = [1.0, 1.0, 1.0];
        p[first] = corners[i]![0]!;
        p[second] = corners[i]![1]!;
        text.append("v q" + i + " =\n p " + p[0] + " " + p[1] + " " + p[2] + "\n");
        face.append(" q" + i);
    }
    return text.toString() + face + "\n";
}

describe("MgfReaderErrorsTest", () => {
    // Each wrong line stops the reading with its error
    it("WrongLinesGiveTheirError", () => {
        const cases = [
            ["c c1 = c2 c3", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["cxy .3", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["cspec 400 700 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["cct", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["cmix 1 r", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["cmix 1 r 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["c r x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["cxy a .3", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["cspec a 700 1 2", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["cspec 400 700 1 x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["cct x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["cmix x r 1 r", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["cmix 1 r x r", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["c 1a", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["cspec 700 400 1 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["cspec 400 700 0 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["cct 10", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["cmix 0 r 0 r", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["c nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["c r = nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["cmix 1 nope 1 r", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["cmix 1 r 1 nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["m m1 = m2 m3", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["rd", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["td .1 .2", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["rs .5", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["ir 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["sides", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["m m x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["ed x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["rs x 0", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["rs .1 x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["ir x 0", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["sides x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["m 1a", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["rd 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["ed -1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["rs 2 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["rs .1 -1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["ir 0 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["sides 3", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["m nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["m m = nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["v v1 = v2 v3", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["p 1 2", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["n 0 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["v a x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["p 1 2 x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["n x 0 1", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["v 1a", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["v nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["v a = nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["f a b nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["sph z", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["cyl z 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["cone z 1 y", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["torus z 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["ring z 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["prism a b c", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["sph z x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["cone z x y 1", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["torus z x 2", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["ring z x 2", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["prism a b c x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["sph z 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["cone z 0 y 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["cone z 1 y -1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["cone z 1 z 1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["torus y 1 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["torus z 2 1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["ring y 1 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["ring z -1 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["prism a b c 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["prism a a a 1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["prism a b c d 1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["sph nope 1", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["cone z 1 nope 1", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["torus nope 1 2", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["ring nope 1 2", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["prism a b nope 1", MgfError.MGF_ERROR_UNDEFINED_REFERENCE],
            ["o x y", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["xf -t 1 0 0 -a", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["i", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS],
            ["o 1a", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE],
            ["o", MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE],
            ["xf", MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE],
            ["i close.mgf -t 1 0 0", MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE],
            ["xf -a 2 -a 2 -a 2 -a 2 -a 2 -a 2 -a 2 -a 2 -a 2", MgfError.MGF_ERROR_OUT_OF_MEMORY],
            ["xf t", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -t 1 0", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -t 1 0 x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -rx", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -ry a", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -rz", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -rq 1", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -s", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -s 0", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -mxx", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -myy", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -mzz", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -mq", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -i x", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["xf -q", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["i good.mgf -q", MgfError.MGF_ERROR_ARGUMENT_TYPE],
            ["i nope.mgf", MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE],
            ["i bad.mgf", MgfError.MGF_ERROR_IN_INCLUDED_FILE],
            ["xf -a 2 -t 1 0 0\ni close.mgf", MgfError.MGF_ERROR_IN_INCLUDED_FILE],
        ];
        expect(statusOf(CONTEXTS, new MgfSceneRecord())).toBe(MgfError.MGF_OK);
        for (const each of cases) {
            expect(statusOf(CONTEXTS + each[0] + "\nf a b c\n", new MgfSceneRecord()), each[0]!.toString()).toBe(
                each[1],
            );
        }
    });

    it("SourceThatCanNotBeOpened", () => {
        const scene = new MgfSceneRecord();
        expect(MgfReader.read(null, "missing.mgf", null, new MgfReaderConfiguration(), scene)).toEqual(
            MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE,
        );
        // An include without a resolver
        expect(MgfReader.read(ofText("i good.mgf\n"), "scene.mgf", null, new MgfReaderConfiguration(), scene)).toEqual(
            MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE,
        );
    });

    // Faces that can not be made are left out and the reading goes on
    it("UnusableFacesAreSkipped", () => {
        const many = "f" + " a".repeat(101);
        const scene = read(CONTEXTS + "v e =\n p 2 0 0\n" + "f a b\n" + many + "\nf a b e\nf a b c\n");
        expect(scene.faces).toHaveLength(1);
        expectPoint(scene.faces[0]!.points[2]!, 0.0, 1.0, 0.0);
    });

    // A convex quadrilateral stays whole on any plane; a concave one is split
    it("Quadrilaterals", () => {
        const square = [
            [0, 0],
            [2, 0],
            [2, 1],
            [0, 1],
        ];
        const arrow = [
            [0, 0],
            [2, 0],
            [0.5, 0.5],
            [0, 2],
        ];
        for (const plane of PLANES) {
            const up = 3 - plane[0]! - plane[1]!;
            const convex = read(polygonOn(plane[0]!, plane[1]!, square));
            expect(convex.faces).toHaveLength(1);
            expect(convex.faces[0]!.points).toHaveLength(4);
            expect(Math.abs(convex.totalArea() - 2.0)).toBeLessThanOrEqual(1e-9);
            const concave = read(polygonOn(plane[0]!, plane[1]!, arrow));
            expect(concave.faces).toHaveLength(2);
            expect(Math.abs(concave.totalArea() - 1.0)).toBeLessThanOrEqual(1e-9);
            for (const face of concave.faces) {
                expect(face.points).toHaveLength(3);
                expectPoint(concave.faceNormal(face), up === 0 ? 1.0 : 0.0, up === 1 ? 1.0 : 0.0, up === 2 ? 1.0 : 0.0);
            }
        }
    });

    // A comb: its notches must stay out of the triangles
    it("PolygonWithNotchesKeepsItsArea", () => {
        const comb = [
            [0, 0],
            [5, 0],
            [5, 3],
            [4, 3],
            [4, 1],
            [3, 1],
            [3, 3],
            [2, 3],
            [2, 1],
            [1, 1],
            [1, 3],
            [0, 3],
        ];
        const star = [
            [0, 0],
            [3, 1],
            [6, -1],
            [4, 2],
            [7, 5],
            [3, 4],
            [1, 7],
            [1.5, 3],
        ];
        for (const plane of PLANES) {
            expect(Math.abs(read(polygonOn(plane[0]!, plane[1]!, comb)).totalArea() - 11.0)).toBeLessThanOrEqual(1e-9);
            let twice = 0.0;
            for (let i = 0; i < star.length; i++) {
                const next = star[(i + 1) % star.length];
                twice += star[i]![0]! * next![1]! - next![0]! * star[i]![1]!;
            }
            expect(Math.abs(read(polygonOn(plane[0]!, plane[1]!, star)).totalArea() - 0.5 * twice)).toBeLessThanOrEqual(
                1e-9,
            );
        }
    });

    // v, c and m without a name select contexts of their own: the named ones keep their values
    it("ContextsWithoutAName", () => {
        const scene = read(CONTEXTS + "v c\nv\n p 7 8 9\n" + "c\nm m\n rd .3\nm\n rd .9\nm m\nf a b c\n");
        expect(scene.faces).toHaveLength(1);
        expectPoint(scene.faces[0]!.points[2]!, 0.0, 1.0, 0.0);
        expect(scene.materials).not.toHaveLength(0);
        expect(
            Math.abs(MgfReaderTestSupport.gray(scene.materials[scene.materials.length - 1]!.reflectionDiffuse) - 0.3),
        ).toBeLessThanOrEqual(1e-3);
    });

    // xf -rx -ry: rotations by the right hand rule, -my, and a mirror inside another one
    it("RotationsAndMirrors", () => {
        const scene = read(
            CONTEXTS +
                "xf -rx 90\nf a b c\nxf\n" +
                "xf -ry 90\nf a b c\nxf\n" +
                "xf -my\nf a b c\nxf\n" +
                "xf -my\nxf -mx -t 5 0 0\nf a b c\nxf\nxf\n",
        );
        expect(scene.faces).toHaveLength(4);
        expectPoint(scene.faces[0]!.points[1]!, 1.0, 0.0, 0.0);
        expectPoint(scene.faces[0]!.points[2]!, 0.0, 0.0, 1.0);
        expectPoint(scene.faces[1]!.points[1]!, 0.0, 0.0, -1.0);
        expectPoint(scene.faces[1]!.points[2]!, 0.0, 1.0, 0.0);
        expectPoint(scene.faces[2]!.points[2]!, 0.0, -1.0, 0.0);
        expect(scene.faces[2]!.reversed).toBe(true);
        // Two mirrors give back the orientation
        expectPoint(scene.faces[3]!.points[1]!, 4.0, 0.0, 0.0);
        expectPoint(scene.faces[3]!.points[2]!, 5.0, -1.0, 0.0);
        expect(scene.faces[3]!.reversed).toBe(false);
    });

    // Objects deeper than the builder accepts are reported; the faces are read
    it("ObjectsNestedTooDeep", () => {
        const scene = read(CONTEXTS + "o deep\n".repeat(101) + "f a b c\n" + "o\n".repeat(101));
        expect(scene.openedObjects).toBe(101);
        expect(scene.closedObjects).toBe(101);
        expect(scene.faces).toHaveLength(1);
    });

    it("ObjectsLeftOpenAreClosedAtTheEnd", () => {
        const scene = read(CONTEXTS + "o outer\no inner\nf a b c\n");
        expect(scene.openedObjects).toBe(2);
        expect(scene.closedObjects).toBe(2);
        expect(scene.keptSurfaces).toBe(1);
    });

    // The walls of a prism take the normals of the vertices of its base, also when it is turned inwards
    it("PrismWithNormals", () => {
        const base =
            "v p0 =\n p 0 0 0\n n -1 -1 0\nv p1 =\n p 1 0 0\n n 1 -1 0\n" +
            "v p2 =\n p 1 1 0\n n 1 1 0\nv p3 =\n p 0 1 0\n n -1 1 0\n";
        const lengths = ["1", "-1"];
        for (const length of lengths) {
            const scene = read(base + "prism p0 p1 p2 p3 " + length + "\n");
            expect(Math.abs(scene.totalArea() - 6.0)).toBeLessThanOrEqual(1e-9);
            let walls = 0;
            for (const face of scene.faces) {
                if (Math.abs(scene.faceNormal(face).z()) > 0.5) {
                    continue;
                }
                walls++;
                for (let k = 0; k < face.points.length; k++) {
                    expect(face.hasNormal[k]!).toBe(true);
                    expectPoint(
                        face.normals[k]!,
                        (face.points[k]!.x() > 0.5 ? 1.0 : -1.0) / Math.sqrt(2.0),
                        (face.points[k]!.y() > 0.5 ? 1.0 : -1.0) / Math.sqrt(2.0),
                        0.0,
                    );
                }
            }
            expect(walls).toBe(4);
        }
    });

    // cspec with samples closer than the ones the color keeps: they are averaged
    it("FineSpectrumIsFiltered", () => {
        const samples = new StringBuilder(" cspec 380 780");
        for (let i = 0; i <= 100; i++) {
            samples.append(i % 2 === 0 ? " .5" : " 1.5");
        }
        const scene = read(
            CONTEXTS +
                "m fine =\n c\n" +
                samples +
                "\n rd .4\nf a b c\n" +
                "m flat =\n c\n cspec 380 780 1 1\n rd .4\nf a b c\n",
        );
        expect(scene.materials).toHaveLength(2);
        for (let i = 0; i < 3; i++) {
            expect(
                Math.abs(scene.materials[0]!.reflectionDiffuse[i]! - scene.materials[1]!.reflectionDiffuse[i]!),
            ).toBeLessThanOrEqual(1e-2);
        }
    });

    // cmix of a chromaticity with a spectrum: the chromaticity needs a spectrum first
    it("ChromaticityMixedWithASpectrum", () => {
        const scene = read(
            CONTEXTS +
                "c green =\n cxy .3 .5\n" +
                "c flat =\n cspec 380 780 1 1\n" +
                "m only =\n c\n cmix 1 green 0 flat\n rd .4\nf a b c\n" +
                "m half =\n c\n cmix .5 green .5 flat\n rd .4\nf a b c\n" +
                "m none =\n c flat\n rd .4\nf a b c\n",
        );
        expect(scene.materials).toHaveLength(3);
        const only = scene.materials[0]!.reflectionDiffuse;
        const half = scene.materials[1]!.reflectionDiffuse;
        const none = scene.materials[2]!.reflectionDiffuse;
        expect(only[1]).toBeGreaterThan(only[0]!);
        expect(only[1]).toBeGreaterThan(only[2]!);
        // The green of the mix is between the ones of its colors
        expect(half[1]).toBeLessThan(only[1]!);
        expect(half[1]).toBeGreaterThan(none[1]!);
    });

    it("SampleSumOfASpectrum", () => {
        const color = new MgfColor();
        expect(color.setBlackBodyTemperatureInKelvin(3000.0)).toBe(MgfError.MGF_OK);
        let sum = 0;
        for (let i = 0; i < MgfColor.NUMBER_OF_SPECTRAL_SAMPLES; i++) {
            sum += color.getSample(i);
        }
        expect(color.getSampleSum()).toBe(sum);
    });

    // The transmittance is scaled below 1, as the reflectance is
    it("ConverterCorrectsWhatIsNotPhysical", () => {
        const scene = read(
            CONTEXTS + "m glass =\n c\n td .9\n ts .3 0\nf a b c\n" + "m dark =\n c\n cxy 1 0\n rd .5\nf a b c\n",
        );
        expect(scene.materials).toHaveLength(2);
        const converter = new MgfMaterialConverter();
        const warnings = new StringBuilder();
        let material = converter.convert(new MgfMaterialDefinition("glass", scene.materials[0]!.mgf, false), {
            warning: (message) => void warnings.append(message).append("\n"),
        });
        expect(warnings.toString()).toBe("invalid material specification: total transmittance shall be < 1\n");
        const diffuse = material.getTransmission()!.getDiffuse();
        const specular = material.getTransmission()!.getNonDiffuse();
        expect(Math.abs(diffuse.g() + specular.g() - 1.0)).toBeLessThanOrEqual(1e-3);
        expect(Math.abs(diffuse.g() - 3.0 * specular.g())).toBeLessThanOrEqual(1e-6);

        // A color without luminance can not have the reflectance asked for
        warnings.setLength(0);
        material = converter.convert(new MgfMaterialDefinition("dark", scene.materials[1]!.mgf, false), {
            warning: (message) => void warnings.append(message).append("\n"),
        });
        expect(warnings.toString()).toContain("invalid color specification (Y<=0) ... setting to black\n");
        expect(material.getReflection()).toBeNull();
    });

    it("ConfigurationOfTheInitialMaterialAndSides", () => {
        const configuration = new MgfReaderConfiguration();
        configuration.setInitialMaterial("base", true);
        expect(statusOf(CONTEXTS + "m\nf a b c\n", new MgfSceneRecord(), configuration)).toBe(MgfError.MGF_OK);
        expect(configuration.getInitialMaterialName()).toBe("base");
        expect(configuration.isInitialMaterialSided()).toBe(true);

        const single = new MgfReaderConfiguration();
        single.setSingleSided(true);
        const scene = new MgfSceneRecord();
        expect(statusOf(CONTEXTS + "m two =\n sides 2\n c\n rd .5\nf a b c\n", scene, single)).toBe(MgfError.MGF_OK);
        expect(scene.materials).toHaveLength(1);
        expect(scene.materials[0]!.sided).toBe(true);
    });
});
