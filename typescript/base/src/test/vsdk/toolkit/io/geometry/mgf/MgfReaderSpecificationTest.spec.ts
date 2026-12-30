// Port of java/base/src/test/vsdk/toolkit/io/geometry/mgf/MgfReaderSpecificationTest.java.
//
// Unit tests of the MGF reader against the MGF specification
// (doc/references/mgfFileFormatSpecs/). They cover what the specification
// defines, also what RenderPark's scenes, where the reader comes from, do not
// use: prism, cct, cspec, cmix, td, ts, ir, sides, ies, the vertex and
// material templates, xf -mx/-mz/-i, includes and the face rules. Each test
// checks the rule of one entity page, not the reader's exact numbers:
// RenderPark's trace gate (rpkCpp doc/mgfPlan.md) pins those.
import { describe, expect, it } from "vitest";
import { Cie } from "vsdk/toolkit/common/color/Cie.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { PhongMaterial } from "vsdk/toolkit/environment/material/PhongMaterial.js";
import { MgfColor } from "vsdk/toolkit/io/geometry/mgf/MgfColor.js";
import { MgfError } from "vsdk/toolkit/io/geometry/mgf/MgfError.js";
import { MgfMaterialConverter } from "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.js";
import { MgfMaterialDefinition } from "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.js";
import { MgfReaderConfiguration } from "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.js";
import { expectDoubleEq, expectGt, expectLt, expectNear } from "../../../GTestAssertions.js";
import {
    type MgfFaceRecord,
    type MgfMaterialRecord,
    MgfReaderTestSupport,
    type MgfSceneRecord,
} from "./MgfReaderTestSupport.js";

const PI = 3.14159265358979323846;

const TRIANGLE = "v a =\n p 0 0 0\n" + "v b =\n p 1 0 0\n" + "v c =\n p 0 1 0\n";

const LAMP = "m lamp =\n c\n ed 100\n";
const WHITE = "m white =\n c\n rd .5\n";

function read(text: string): MgfSceneRecord {
    return MgfReaderTestSupport.read(text);
}

function expectPoint(p: Vector3Dd, x: number, y: number, z: number): void {
    expectNear(x, p.x(), 1e-9);
    expectNear(y, p.y(), 1e-9);
    expectNear(z, p.z(), 1e-9);
}

function centroid(scene: MgfSceneRecord, face: MgfFaceRecord): Vector3Dd {
    const p = scene.facePoints(face);
    let sum = new Vector3Dd(0.0, 0.0, 0.0);
    for (const point of p) {
        sum = sum.add(point);
    }
    return sum.multiply(1.0 / p.length);
}

/** Counts the faces whose normal points away from (outward, [0]) or
towards (inward, [1]) the center */
function countOrientation(scene: MgfSceneRecord, center: Vector3Dd): number[] {
    const count = [0, 0];
    for (const face of scene.faces) {
        const side = scene.faceNormal(face).dotProduct(centroid(scene, face).subtract(center));
        if (side > 0.0) {
            count[0]!++;
        } else if (side < 0.0) {
            count[1]!++;
        }
    }
    return count;
}

/** The tessellated area is below the exact area and not far from it */
function expectTessellatedArea(scene: MgfSceneRecord, exactArea: number): void {
    const area = scene.totalArea();
    expect(area).toBeLessThanOrEqual(exactArea * (1.0 + 1e-9));
    expect(area).toBeGreaterThan(exactArea * 0.85);
}

/** A material named m on one triangle */
function materialOnTriangle(materialLines: string): string {
    return TRIANGLE + "m m =\n" + materialLines + "f a b c\n";
}

function whiteEfficacyInLumensPerWatt(): number {
    const colorSpace = new Cie();
    return colorSpace.getEfficacyInLumensPerWatt();
}

/** Emitted power (in the builder's units) and number of the faces whose
material emits, in emittingFaces[0] */
function emittedPower(scene: MgfSceneRecord, emittingFaces: number[]): number {
    let power = 0.0;
    emittingFaces[0] = 0;
    for (const face of scene.faces) {
        const material = scene.materials[face.material]!;
        if (material.hasEmission) {
            power += scene.faceArea(face) * MgfReaderTestSupport.gray(material.emissionDiffuse);
            emittingFaces[0]!++;
        }
    }
    return power;
}

function divisions(lights: number, reflectors: number): MgfReaderConfiguration {
    const configuration = new MgfReaderConfiguration();
    configuration.setLightQuarterCircleDivs(lights);
    configuration.setReflectorQuarterCircleDivs(reflectors);
    return configuration;
}

/** The material the converter makes of the record of a material read */
function convert(converter: MgfMaterialConverter, record: MgfMaterialRecord): PhongMaterial {
    const definition = new MgfMaterialDefinition(record.name, record.mgf, record.sided);
    return converter.convert(definition, null);
}

describe("MgfReaderSpecificationTest", () => {
    // f: right hand rule
    it("faceNormalFollowsTheRightHandRule", () => {
        const scene = read(TRIANGLE + "f a b c\nf a c b\n");
        expect(scene.faces.length).toBe(2);
        expectPoint(scene.faceNormal(scene.faces[0]!), 0.0, 0.0, 1.0);
        expectPoint(scene.faceNormal(scene.faces[1]!), 0.0, 0.0, -1.0);
    });

    // f: N vertices, possibly concave
    it("concavePolygonKeepsItsArea", () => {
        const scene = read(
            "v v1 =\n p 0 0 0\nv v2 =\n p 2 0 0\nv v3 =\n p 2 1 0\n" +
                "v v4 =\n p 1 1 0\nv v5 =\n p 1 2 0\nv v6 =\n p 0 2 0\n" +
                "f v1 v2 v3 v4 v5 v6\n",
        );
        expect(scene.faces.length).toBeGreaterThan(0);
        expectNear(3.0, scene.totalArea(), 1e-9);
        for (const face of scene.faces) {
            expectPoint(scene.faceNormal(face), 0.0, 0.0, 1.0);
        }
    });

    // fh is not an MGF entity: like any unknown entity, it is ignored
    it("unknownEntitiesAreIgnored", () => {
        const scene = read(TRIANGLE + "fh a b c - a b c\nunknown 1 2 3\nf a b c\n");
        expect(scene.faces.length).toBe(1);
    });

    // Comments and backslash continuation (MGF basics)
    it("commentsAndContinuedLines", () => {
        const scene = read(
            "# a comment\n" + "v a =\n p 0 \\\n 0 0\n" + "v b =\n p 1 0 0\nv c =\n p 0 1 0\n" + "f a \\\n b c\n",
        );
        expect(scene.faces.length).toBe(1);
        expectPoint(scene.faces[0]!.points[1]!, 1.0, 0.0, 0.0);
    });

    // A line has any length: here a comment and a face of more than 4 096 characters
    it("longLines", () => {
        const padding = " ".repeat(5000);
        const scene = read("#" + padding + "comment\n" + TRIANGLE + "f a" + padding + "b \\\n" + padding + "c\n");
        expect(scene.faces.length).toBe(1);
        expectPoint(scene.faces[0]!.points[2]!, 0.0, 1.0, 0.0);
    });

    // CRLF line ends read as LF ones, a backslash before CRLF included
    it("crlfLineEnds", () => {
        const scene = read(
            "v a =\r\n p 0 \\\r\n 0 0\r\n" + "v b =\r\n p 1 0 0\r\nv c =\r\n p 0 1 0\r\n" + "f a \\\r\n b c\r\n",
        );
        expect(scene.faces.length).toBe(1);
        expectPoint(scene.faces[0]!.points[1]!, 1.0, 0.0, 0.0);
    });

    // v id = template; v id re-establishes; the position is taken when used
    it("vertexTemplateAndPositionAtUse", () => {
        const scene = read(
            "v a =\n p 1 2 3\n n 0 0 1\n" +
                "v b = a\n p 4 5 6\n" +
                "v c =\n p 0 9 0\n" +
                "f a b c\n" +
                "v a\n p 7 8 9\n" +
                "f a b c\n",
        );
        expect(scene.faces.length).toBe(2);
        const first = scene.faces[0]!;
        expectPoint(first.points[0]!, 1.0, 2.0, 3.0);
        expectPoint(first.points[1]!, 4.0, 5.0, 6.0);
        // The template's normal is copied with its position
        expect(first.hasNormal[0]).toBe(true);
        expect(first.hasNormal[1]).toBe(true);
        expectPoint(first.normals[1]!, 0.0, 0.0, 1.0);
        expect(first.hasNormal[2]).toBe(false);
        expectPoint(scene.faces[1]!.points[0]!, 7.0, 8.0, 9.0);
    });

    // n: the normal is normalized
    it("vertexNormalIsNormalized", () => {
        const scene = read(
            "v a =\n p 0 0 0\n n 0 0 5\nv b =\n p 1 0 0\n n 0 0 5\nv c =\n p 0 1 0\n n 0 0 5\nf a b c\n",
        );
        expect(scene.faces.length).toBe(1);
        expectPoint(scene.faces[0]!.normals[0]!, 0.0, 0.0, 1.0);
    });

    // xf -t, -rz, -s
    it("transformTranslateRotateScale", () => {
        const scene = read(TRIANGLE + "xf -s 2 -rz 90 -t 0 0 1\nf a b c\nxf\nf a b c\n");
        expect(scene.faces.length).toBe(2);
        // (1, 0, 0) scaled by 2, turned 90 degrees about Z, then lifted
        expectPoint(scene.faces[0]!.points[1]!, 0.0, 2.0, 1.0);
        // xf by itself pops the transform
        expectPoint(scene.faces[1]!.points[1]!, 1.0, 0.0, 0.0);
    });

    // xf -mx / -mz: mirrored points, and the face keeps its true orientation
    it("transformMirrors", () => {
        const scene = read(TRIANGLE + "xf -mx\nf a b c\nxf\nxf -mz\nf a b c\nxf\n");
        expect(scene.faces.length).toBe(2);
        expectPoint(scene.faces[0]!.points[1]!, -1.0, 0.0, 0.0);
        expect(scene.faces[0]!.reversed).toBe(true);
        // Mirror of the normal (0, 0, 1) about the Y-Z plane
        expectPoint(scene.faceNormal(scene.faces[0]!), 0.0, 0.0, 1.0);
        expect(scene.faces[1]!.reversed).toBe(true);
        // Mirror of the normal (0, 0, 1) about the X-Y plane
        expectPoint(scene.faceNormal(scene.faces[1]!), 0.0, 0.0, -1.0);
    });

    // xf -i N repeats the following arguments
    it("transformIteration", () => {
        const scene = read(TRIANGLE + "xf -i 3 -t 1 0 0\nf a b c\nxf\n");
        expect(scene.faces.length).toBe(1);
        expectPoint(scene.faces[0]!.points[0]!, 3.0, 0.0, 0.0);
    });

    // xf -a N makes N instances, each one moved by the following arguments once more
    it("transformArray", () => {
        const scene = read(TRIANGLE + "xf -a 3 -t 2 0 0\nf a b c\nxf\n");
        expect(scene.faces.length).toBe(3);
        expectPoint(scene.faces[0]!.points[0]!, 0.0, 0.0, 0.0);
        expectPoint(scene.faces[1]!.points[0]!, 2.0, 0.0, 0.0);
        expectPoint(scene.faces[2]!.points[0]!, 4.0, 0.0, 0.0);
    });

    // i: path relative to the including file, with a transform
    it("includeWithTransform", () => {
        const files = [
            ["scene.mgf", "i part.mgf -t 0 0 2\ni part.mgf\n"],
            ["part.mgf", TRIANGLE + "f a b c\n"],
        ];
        const scene = MgfReaderTestSupport.read(files);
        expect(scene.faces.length).toBe(2);
        expectPoint(scene.faces[0]!.points[1]!, 1.0, 0.0, 2.0);
        expectPoint(scene.faces[1]!.points[1]!, 1.0, 0.0, 0.0);
    });

    // o: nested object contexts
    it("nestedObjects", () => {
        const scene = read(TRIANGLE + "o body\no arm\nf a b c\no\nf a b c\no\n");
        expect(scene.openedObjects).toBe(2);
        expect(scene.closedObjects).toBe(2);
        expect(scene.faces.length).toBe(2);
    });

    // o: the object name is the entity's argument, also on a continued line or
    // after several blanks
    it("objectNameIsTheArgument", () => {
        const scene = read(TRIANGLE + "o \\\nbody\nf a b c\no\no  \tarm  \nf a b c\no\n");
        expect(scene.keptSurfaceNames.length).toBe(2);
        expect(scene.keptSurfaceNames[0]).toBe("body");
        expect(scene.keptSurfaceNames[1]).toBe("arm");
    });

    // m: default material is a perfect black absorber, and templates
    it("materialTemplateAndReselection", () => {
        const scene = read(
            TRIANGLE + "m a =\n c\n rd .5\nf a b c\n" + "m b = a\nf a b c\n" + "m a\nf a b c\n" + "m\nf a b c\n",
        );
        expect(scene.faces.length).toBe(4);
        const a = scene.materials[scene.faces[0]!.material]!;
        const b = scene.materials[scene.faces[1]!.material]!;
        expect(a.name).toBe("a");
        expect(b.name).toBe("b");
        expectNear(0.5, MgfReaderTestSupport.gray(b.reflectionDiffuse), 1e-6);
        expect(scene.faces[2]!.material).toBe(scene.faces[0]!.material);
        const unnamed = scene.materials[scene.faces[3]!.material]!;
        expect(unnamed.hasReflection).toBe(false);
        expect(unnamed.hasTransmission).toBe(false);
        expect(unnamed.hasEmission).toBe(false);
    });

    // rd, rs: photometric reflectances; roughness to Phong exponent (0.6/alpha)^2
    it("reflectances", () => {
        const scene = read(materialOnTriangle(" c\n rd .3\n rs .2 .05\n"));
        expect(scene.materials.length).toBe(1);
        const m = scene.materials[0]!;
        expectNear(0.3, MgfReaderTestSupport.gray(m.reflectionDiffuse), 1e-6);
        expectNear(0.2, MgfReaderTestSupport.gray(m.reflectionSpecular), 1e-6);
        expectNear(144.0, m.reflectionExponent, 1e-9);
    });

    // td, ts, ir
    it("transmittances", () => {
        const scene = read(materialOnTriangle(" ir 1.4 0\n c\n td .3\n ts .4 .05\n"));
        expect(scene.materials.length).toBe(1);
        const m = scene.materials[0]!;
        expect(m.hasTransmission).toBe(true);
        expectNear(0.3, MgfReaderTestSupport.gray(m.transmissionDiffuse), 1e-6);
        expectNear(0.4, MgfReaderTestSupport.gray(m.transmissionSpecular), 1e-6);
        expectNear(144.0, m.transmissionExponent, 1e-9);
        expectDoubleEq(1.4, m.refractionIndexReal);
        expectDoubleEq(0.0, m.refractionIndexImaginary);
    });

    // ir: complex index of refraction
    it("complexRefractionIndex", () => {
        const scene = read(materialOnTriangle(" ir .770058 6.08351\n c\n ts .5 0\n"));
        expect(scene.materials.length).toBe(1);
        expectDoubleEq(0.770058, scene.materials[0]!.refractionIndexReal);
        expectDoubleEq(6.08351, scene.materials[0]!.refractionIndexImaginary);
    });

    // ed: emittance in lumen per square meter, in watts through the efficacy of
    // its color
    it("emittance", () => {
        const scene = read(materialOnTriangle(" c\n ed 100\n"));
        expect(scene.materials.length).toBe(1);
        expect(scene.materials[0]!.hasEmission).toBe(true);
        const colorEfficacyInLumensPerWatt = scene.materials[0]!.mgf.getDiffuseEmission()
            .getColor()
            .withRepresentation(MgfColor.EFFICACY_IS_SET)
            .getEfficacyInLumensPerWatt();
        expectNear(
            100.0,
            MgfReaderTestSupport.gray(scene.materials[0]!.emissionDiffuse) * colorEfficacyInLumensPerWatt,
            1e-6,
        );
    });

    // sides: two-sided by default, one-sided surfaces have no back face
    it("sides", () => {
        const scene = read(TRIANGLE + "m two =\n c\n rd .5\nf a b c\n" + "m one =\n sides 1\n c\n rd .5\nf a b c\n");
        expect(scene.faces.length).toBe(2);
        expect(scene.faces[0]!.withBackFace).toBe(true);
        expect(scene.materials[scene.faces[0]!.material]!.sided).toBe(false);
        expect(scene.faces[1]!.withBackFace).toBe(false);
        expect(scene.materials[scene.faces[1]!.material]!.sided).toBe(true);
    });

    // c, cxy: named colors and templates
    it("namedColorAndTemplate", () => {
        const scene = read(
            TRIANGLE +
                "c red =\n cxy .64 .33\n" +
                "c alias = red\n" +
                "m m1 =\n c red\n rd .2\nf a b c\n" +
                "m m2 =\n c alias\n rd .2\nf a b c\n" +
                "m m3 =\n c\n rd .2\nf a b c\n",
        );
        expect(scene.materials.length).toBe(3);
        const red = scene.materials[0]!.reflectionDiffuse;
        const alias = scene.materials[1]!.reflectionDiffuse;
        const grey = scene.materials[2]!.reflectionDiffuse;
        expect(red[0]).toBeGreaterThan(red[1]!);
        expect(red[0]).toBeGreaterThan(red[2]!);
        for (let i = 0; i < 3; i++) {
            expectDoubleEq(red[i]!, alias[i]!);
        }
        // The unnamed color is neutral grey, with the same luminance
        expectNear(0.2, MgfReaderTestSupport.gray(grey), 1e-6);
        expectNear(MgfReaderTestSupport.gray(grey), MgfReaderTestSupport.gray(red), 1e-6);
    });

    // cxy: x, y "must fit within the curve of the visible spectrum"
    it("spectralLocus", () => {
        // Spectral colors (CIE 1931: 450, 515.5 between two samples, 520, 600
        // and 700 nm), the middle of the line of purples and white are inside
        expect(MgfColor.isInsideSpectralLocus(0.15664, 0.01771)).toBe(true);
        expect(MgfColor.isInsideSpectralLocus((0.03885 + 0.04533) / 2.0, (0.81202 + 0.81939) / 2.0)).toBe(true);
        expect(MgfColor.isInsideSpectralLocus(0.0743, 0.8338)).toBe(true);
        expect(MgfColor.isInsideSpectralLocus(0.62704, 0.37249)).toBe(true);
        expect(MgfColor.isInsideSpectralLocus(0.73469, 0.26531)).toBe(true);
        expect(MgfColor.isInsideSpectralLocus((0.17556 + 0.73469) / 2.0, (0.00529 + 0.26531) / 2.0)).toBe(true);
        expect(MgfColor.isInsideSpectralLocus(1.0 / 3.0, 1.0 / 3.0)).toBe(true);
        // Just outside: 0.001 beyond 520 nm, and yellow 0.5 0.5
        expect(MgfColor.isInsideSpectralLocus(0.0743, 0.8348)).toBe(false);
        expect(MgfColor.isInsideSpectralLocus(0.5, 0.5)).toBe(false);
        // Inside the triangle x, y >= 0, x + y <= 1, outside the locus
        expect(MgfColor.isInsideSpectralLocus(0.0, 0.38)).toBe(false);
        expect(MgfColor.isInsideSpectralLocus(0.75, 0.1)).toBe(false);
        expect(MgfColor.isInsideSpectralLocus(0.4, 0.0)).toBe(false);
        expect(MgfColor.isInsideSpectralLocus(0.0, 1.0)).toBe(false);
        expect(MgfColor.isInsideSpectralLocus(0.0, 0.0)).toBe(false);
    });

    // cxy outside the locus: a warning that keeps the color, as other readers
    // accept it; an error in strict mode, which leaves the color unchanged
    it("cxyOutsideTheLocus", () => {
        const scene =
            TRIANGLE +
            "c named =\n cxy .3 .3\n" +
            "m m1 =\n c named\n rd .5\nf a b c\n" +
            "c named\n cxy 0 .38\n" +
            "m m2 =\n c named\n rd .5\nf a b c\n";
        const lenient = read(scene);
        expect(lenient.materials.length).toBe(2);
        expect(lenient.materials[1]!.mgf.getDiffuseReflection().getColor().getChromaticityX()).toBe(0.0);
        expect(lenient.materials[1]!.mgf.getDiffuseReflection().getColor().getChromaticityY()).toBe(0.38);

        const configuration = new MgfReaderConfiguration();
        configuration.setStrict(true);
        const strict = MgfReaderTestSupport.read(scene, configuration);
        expect(strict.materials.length).toBe(1);
        expect(strict.faces.length).toBe(1);
        expect(strict.materials[0]!.mgf.getDiffuseReflection().getColor().getChromaticityX()).toBe(0.3);
    });

    // cxy outside the triangle is an error and leaves the color unchanged
    it("cxyOutsideTheTriangle", () => {
        const color = new MgfColor();
        expect(color.setChromaticity(0.3, 0.3)).toBe(MgfError.MGF_OK);
        expect(color.setChromaticity(0.8, 0.8)).toBe(MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE);
        expect(color.setChromaticity(-0.1, 0.3)).toBe(MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE);
        expect(color.getChromaticityX()).toBe(0.3);
        expect(color.getChromaticityY()).toBe(0.3);
    });

    // cspec: a flat spectrum is equal-energy grey; a long wave spectrum is red
    it("spectralColor", () => {
        const scene = read(
            TRIANGLE +
                "m grey =\n c\n rd .4\nf a b c\n" +
                "m flat =\n c\n cspec 380 780 1 1 1 1 1 1 1 1 1\n rd .4\nf a b c\n" +
                "m red =\n c\n cspec 600 700 1 1 1\n rd .4\nf a b c\n",
        );
        expect(scene.materials.length).toBe(3);
        const grey = scene.materials[0]!.reflectionDiffuse;
        const flat = scene.materials[1]!.reflectionDiffuse;
        const red = scene.materials[2]!.reflectionDiffuse;
        for (let i = 0; i < 3; i++) {
            expectNear(grey[i]!, flat[i]!, 2e-3);
        }
        expect(red[0]).toBeGreaterThan(red[1]!);
        expect(red[0]).toBeGreaterThan(red[2]!);
    });

    // cct: black body color; a cool body is red, a hot one blue
    it("colorTemperature", () => {
        const scene = read(
            TRIANGLE + "m warm =\n c\n cct 2000\n rd .4\nf a b c\n" + "m cold =\n c\n cct 20000\n rd .4\nf a b c\n",
        );
        expect(scene.materials.length).toBe(2);
        const warm = scene.materials[0]!.reflectionDiffuse;
        const cold = scene.materials[1]!.reflectionDiffuse;
        expect(warm[0]).toBeGreaterThan(warm[2]!);
        expect(cold[2]).toBeGreaterThan(cold[0]!);
        expectNear(0.4, MgfReaderTestSupport.gray(warm), 1e-3);
        expectNear(0.4, MgfReaderTestSupport.gray(cold), 1e-3);
    });

    // cmix: the mix of a color with itself is that color, for CIE and spectral colors;
    // a mix of red and blue lies between them
    it("colorMix", () => {
        const scene = read(
            TRIANGLE +
                "c red =\n cxy .64 .33\n" +
                "c blue =\n cxy .15 .06\n" +
                "c redTwice =\n cmix 1 red 3 red\n" +
                "c purple =\n cmix 1 red 1 blue\n" +
                "c long =\n cspec 600 700 1 1 1\n" +
                "c longTwice =\n cmix 2 long 1 long\n" +
                "m m1 =\n c red\n rd .2\nf a b c\n" +
                "m m2 =\n c redTwice\n rd .2\nf a b c\n" +
                "m m3 =\n c purple\n rd .2\nf a b c\n" +
                "m m4 =\n c long\n rd .2\nf a b c\n" +
                "m m5 =\n c longTwice\n rd .2\nf a b c\n",
        );
        expect(scene.materials.length).toBe(5);
        const red = scene.materials[0]!.reflectionDiffuse;
        const redTwice = scene.materials[1]!.reflectionDiffuse;
        const purple = scene.materials[2]!.reflectionDiffuse;
        const longWave = scene.materials[3]!.reflectionDiffuse;
        const longTwice = scene.materials[4]!.reflectionDiffuse;
        for (let i = 0; i < 3; i++) {
            expectNear(red[i]!, redTwice[i]!, 1e-9);
            expectNear(longWave[i]!, longTwice[i]!, 1e-3);
        }
        expect(purple[0]).toBeGreaterThan(purple[1]!);
        expect(purple[2]).toBeGreaterThan(purple[1]!);
    });

    // ies: a light distribution file, which the reader skips with a warning; the rest of the scene is read
    it("iesIsSkipped", () => {
        const scene = read(TRIANGLE + "ies lamp.ies -m .5\nf a b c\n");
        expect(scene.faces.length).toBe(1);
    });

    // prism: the specification's unit cube; closed, outward, or inward for a negative length
    it("prism", () => {
        const base = "v cv0 =\n p 0 0 0\nv cv1 =\n p 0 1 0\nv cv2 =\n p 1 1 0\nv cv3 =\n p 1 0 0\n";

        const cube = read(base + "prism cv0 cv1 cv2 cv3 1\n");
        expect(cube.faces.length).toBeGreaterThan(0);
        expectNear(6.0, cube.totalArea(), 1e-9);
        let count = countOrientation(cube, new Vector3Dd(0.5, 0.5, 0.5));
        expect(count[1]).toBe(0);
        expect(count[0]).toBe(cube.faces.length);

        const inverted = read(base + "prism cv0 cv1 cv2 cv3 -1\n");
        expect(inverted.faces.length).toBeGreaterThan(0);
        expectNear(6.0, inverted.totalArea(), 1e-9);
        count = countOrientation(inverted, new Vector3Dd(0.5, 0.5, -0.5));
        expect(count[0]).toBe(0);
        expect(count[1]).toBe(inverted.faces.length);
    });

    // sph: outward, or inward for a negative radius
    it("sphere", () => {
        const sphere = read("v c =\n p 1 2 3\nsph c 2\n");
        expectTessellatedArea(sphere, 4.0 * PI * 4.0);
        let count = countOrientation(sphere, new Vector3Dd(1.0, 2.0, 3.0));
        expect(count[1]).toBe(0);

        const inverted = read("v c =\n p 1 2 3\nsph c -2\n");
        count = countOrientation(inverted, new Vector3Dd(1.0, 2.0, 3.0));
        expect(count[0]).toBe(0);
        expect(count[1]).toBeGreaterThan(0);
    });

    // cyl: open, outward, or inward for a negative radius
    it("cylinder", () => {
        const ends = "v v1 =\n p 0 0 0\nv v2 =\n p 0 0 3\n";
        const cylinder = read(ends + "cyl v1 1 v2\n");
        expectTessellatedArea(cylinder, 2.0 * PI * 1.0 * 3.0);
        let count = countOrientation(cylinder, new Vector3Dd(0.0, 0.0, 1.5));
        expect(count[1]).toBe(0);

        const inverted = read(ends + "cyl v1 -1 v2\n");
        count = countOrientation(inverted, new Vector3Dd(0.0, 0.0, 1.5));
        expect(count[0]).toBe(0);
        expect(count[1]).toBeGreaterThan(0);
    });

    // cone: open, one radius may be zero
    it("cone", () => {
        const cone = read("v v1 =\n p 0 0 0\nv v2 =\n p 0 0 4\ncone v1 3 v2 0\n");
        // Lateral area pi r s, slant s = 5
        expectTessellatedArea(cone, PI * 3.0 * 5.0);
        const count = countOrientation(cone, new Vector3Dd(0.0, 0.0, 1.0));
        expect(count[1]).toBe(0);
    });

    // ring: faces along the center's normal
    it("ring", () => {
        const ring = read("v c =\n p 0 0 1\n n 0 0 1\nring c 1 2\n");
        expectTessellatedArea(ring, PI * (4.0 - 1.0));
        for (const face of ring.faces) {
            expectPoint(ring.faceNormal(face), 0.0, 0.0, 1.0);
        }
        const disk = read("v c =\n p 0 0 1\n n 0 0 -1\nring c 0 2\n");
        expectTessellatedArea(disk, PI * 4.0);
        for (const face of disk.faces) {
            expectPoint(disk.faceNormal(face), 0.0, 0.0, -1.0);
        }
    });

    // torus: outward, or inward for negative radii
    it("torus", () => {
        const torus = read("v c =\n p 0 0 0\n n 0 0 1\ntorus c 1 3\n");
        // Tube radius 1 around a circle of radius 2
        expectTessellatedArea(torus, 4.0 * PI * PI * 2.0 * 1.0);
        expect(torus.faces.length).toBeGreaterThan(0);
        let inward = 0;
        for (const face of torus.faces) {
            // Away from the tube's center line
            const p = centroid(torus, face);
            const radial = Math.sqrt(p.x() * p.x() + p.y() * p.y());
            const tubeCenter = new Vector3Dd((2.0 * p.x()) / radial, (2.0 * p.y()) / radial, 0.0);
            const side = torus.faceNormal(face).dotProduct(p.subtract(tubeCenter));
            if (side <= 0.0) {
                inward++;
            }
        }
        expect(inward).toBe(0);

        const inverted = read("v c =\n p 0 0 0\n n 0 0 1\ntorus c -1 -3\n");
        expect(inverted.faces.length).toBe(torus.faces.length);
        for (const face of inverted.faces) {
            const p = centroid(inverted, face);
            const radial = Math.sqrt(p.x() * p.x() + p.y() * p.y());
            const tubeCenter = new Vector3Dd((2.0 * p.x()) / radial, (2.0 * p.y()) / radial, 0.0);
            expect(inverted.faceNormal(face).dotProduct(p.subtract(tubeCenter))).toBeLessThan(0.0);
        }
    });

    // Lights (emitting materials) and reflectors take their own quarter circle
    // divisions: a sphere has 4n x 2n faces for n divisions
    it("lightsAndReflectorsTakeTheirOwnDivisions", () => {
        const scene = LAMP + "v c =\n p 0 0 0\nsph c 1\n" + WHITE + "v d =\n p 5 0 0\nsph d 1\n";
        const classic = MgfReaderTestSupport.read(scene, divisions(4, 4));
        const coarse = MgfReaderTestSupport.read(scene, divisions(1, 4));
        const lightFaces = [0];
        emittedPower(classic, lightFaces);
        expect(lightFaces[0]).toBe(16 * 8);
        expect(classic.faces.length).toBe(2 * 16 * 8);
        emittedPower(coarse, lightFaces);
        expect(lightFaces[0]).toBe(4 * 2);
        expect(coarse.faces.length).toBe(4 * 2 + 16 * 8);

        const fine = MgfReaderTestSupport.read(scene, divisions(4, 2));
        emittedPower(fine, lightFaces);
        expect(lightFaces[0]).toBe(16 * 8);
        expect(fine.faces.length).toBe(16 * 8 + 8 * 4);
    });

    // A light tessellated with other divisions than the reflectors keeps the
    // power it has with theirs, on every curved primitive; with equal divisions
    // its material is the one written
    it("tessellatedLightKeepsItsPower", () => {
        const primitives = [
            "v c =\n p 0 0 0\nsph c 1\n",
            "v v1 =\n p 0 0 0\nv v2 =\n p 0 0 3\ncyl v1 1 v2\n",
            "v v1 =\n p 0 0 0\nv v2 =\n p 0 0 4\ncone v1 3 v2 1\n",
            "v c =\n p 0 0 1\n n 0 0 1\nring c 1 2\n",
            "v c =\n p 0 0 0\n n 0 0 1\ntorus c 1 3\n",
        ];
        for (const primitive of primitives) {
            const scene = LAMP + primitive;
            const classic = MgfReaderTestSupport.read(scene, divisions(4, 4));
            const classicFaces = [0];
            const classicPower = emittedPower(classic, classicFaces);
            expectGt(classicPower, 0.0, primitive);
            expect(classic.materials[classic.faces[0]!.material]!.name).toBe("lamp");
            for (let lights = 1; lights <= 3; lights++) {
                const coarse = MgfReaderTestSupport.read(scene, divisions(lights, 4));
                const coarseFaces = [0];
                const coarsePower = emittedPower(coarse, coarseFaces);
                expectLt(coarseFaces[0]!, classicFaces[0]!, primitive);
                expectLt(coarse.totalArea(), classic.totalArea(), primitive);
                expectNear(coarsePower, classicPower, 1e-12 * classicPower, primitive);
                expect(coarse.materials[coarse.faces[0]!.material]!.name).toBe("lamp (tessellated light)");
            }
        }
    });

    // After a tessellated light, the faces of its material and of the others
    // have the materials written: the scaled one is never found by its name
    it("tessellatedLightLeavesTheMaterialsAsWritten", () => {
        const scene =
            TRIANGLE +
            LAMP +
            "f a b c\n" +
            "v s =\n p 0 0 5\nsph s 1\n" +
            "f a b c\n" +
            WHITE +
            "f a b c\n" +
            "m lamp\nf a b c\n" +
            "sph s 1\n" +
            "m lamp\n ed 50\nsph s 1\nf a b c\n";
        const classic = MgfReaderTestSupport.read(scene, divisions(4, 4));
        const coarse = MgfReaderTestSupport.read(scene, divisions(1, 4));
        // The triangles, in order, and their emission
        const classicTriangles: number[] = [];
        const coarseTriangles: number[] = [];
        const coarseNames: string[] = [];
        for (const face of classic.faces) {
            if (face.points.length === 3 && Math.abs(classic.faceArea(face) - 0.5) < 1e-12) {
                classicTriangles.push(MgfReaderTestSupport.gray(classic.materials[face.material]!.emissionDiffuse));
            }
        }
        for (const face of coarse.faces) {
            if (face.points.length === 3 && Math.abs(coarse.faceArea(face) - 0.5) < 1e-12) {
                const material = coarse.materials[face.material]!;
                coarseTriangles.push(MgfReaderTestSupport.gray(material.emissionDiffuse));
                coarseNames.push(material.name);
            }
        }
        expect(classicTriangles.length).toBe(5);
        expect(coarseTriangles.length).toBe(5);
        for (let i = 0; i < classicTriangles.length; i++) {
            expectDoubleEq(coarseTriangles[i]!, classicTriangles[i]!, String(i));
        }
        expect(coarseNames[0]).toBe("lamp");
        expect(coarseNames[1]).toBe("lamp");
        expect(coarseNames[2]).toBe("white");
        expect(coarseNames[3]).toBe("lamp");
        expect(coarseNames[4]).toBe("lamp");
        expectLt(classicTriangles[4]!, classicTriangles[0]!);
        // Sums over hundreds of faces: rounding of 1e-12 relative
        const lightFaces = [0];
        expectNear(
            emittedPower(coarse, lightFaces),
            emittedPower(classic, lightFaces),
            1e-10 * emittedPower(classic, lightFaces),
        );
    });

    // The MGF material reaches the scene builder as written: the spectrum of a
    // component's color, its luminous efficacy, and a complex index of
    // refraction, also on an opaque material

    // cspec: the spectrum is kept, cut to 380-780 nm
    it("spectrumReachesTheBuilder", () => {
        const scene = read(
            materialOnTriangle(" c\n cspec 360 800 1 1 1 1 1 1 1 1 1 1 1 1 0 0 0 0 0 0 0 0 0 0 0\n rd .5\n"),
        );
        expect(scene.materials.length).toBe(1);
        const color = scene.materials[0]!.mgf.getDiffuseReflection().getColor();
        expect(color.getFlags() & MgfColor.DEFINED_WITH_SPECTRUM).not.toBe(0);
        const nominal = MgfColor.NOMINAL_MAXIMUM_SAMPLE_VALUE;
        expect(color.getSample(0)).toBeGreaterThan(0.99 * nominal); // 380 nm
        expect(color.getSample(MgfColor.NUMBER_OF_SPECTRAL_SAMPLES - 1)).toBeLessThan(0.01 * nominal); // 780 nm
        expectDoubleEq(0.5, scene.materials[0]!.mgf.getDiffuseReflection().getValue());
    });

    // cct: a black body of 3000 K is red, its spectrum rises with the wavelength
    it("blackBodySpectrumReachesTheBuilder", () => {
        const scene = read(materialOnTriangle(" c\n cct 3000\n ed 10\n"));
        expect(scene.materials.length).toBe(1);
        const color = scene.materials[0]!.mgf.getDiffuseEmission().getColor();
        expect(color.getSample(0)).toBeLessThan(color.getSample(20));
        expect(color.getSample(20)).toBeLessThan(color.getSample(MgfColor.NUMBER_OF_SPECTRAL_SAMPLES - 1));
    });

    // The efficacy of a color: the default (equal energy) white has 178.006 lm/W,
    // a pure 555 nm green is the most efficient color
    it("efficacyReachesTheBuilder", () => {
        const scene = read(
            TRIANGLE + "m white =\n c\n ed 1\nf a b c\n" + "m green =\n c\n cspec 550 560 1 1\n ed 1\nf a b c\n",
        );
        expect(scene.materials.length).toBe(2);
        const all = MgfColor.XY_IS_SET | MgfColor.SPECTRUM_IS_SET | MgfColor.EFFICACY_IS_SET;
        const white = scene.materials[0]!.mgf.getDiffuseEmission().getColor().withRepresentation(all);
        const green = scene.materials[1]!.mgf.getDiffuseEmission().getColor().withRepresentation(all);
        expectDoubleEq(178.006, white.getEfficacyInLumensPerWatt());
        expect(green.getEfficacyInLumensPerWatt()).toBeGreaterThan(600.0);
        expect(green.getEfficacyInLumensPerWatt()).toBeLessThanOrEqual(683.0);
    });

    // ir with an imaginary part is a metal: the definition keeps it even when the
    // material does not transmit. The default conversion keeps the index of
    // transmitting materials only (C4)
    it("complexIndexOfAnOpaqueMaterial", () => {
        const scene = read(materialOnTriangle(" ir .2 3\n c\n rs .5 .02\n"));
        expect(scene.materials.length).toBe(1);
        expectDoubleEq(0.2, scene.materials[0]!.mgf.getRefractionIndexReal());
        expectDoubleEq(3.0, scene.materials[0]!.mgf.getRefractionIndexImaginary());
        expect(scene.materials[0]!.hasTransmission).toBe(false);
        expectDoubleEq(0.0, scene.materials[0]!.refractionIndexImaginary);
    });

    // rs, ts: the roughness is kept as written, beside the Phong exponent
    it("roughnessReachesTheBuilder", () => {
        const scene = read(materialOnTriangle(" c\n rs .3 .05\n ts .2 .1\n"));
        expect(scene.materials.length).toBe(1);
        expectDoubleEq(0.05, scene.materials[0]!.mgf.getSpecularReflection().getRoughness());
        expectDoubleEq(0.1, scene.materials[0]!.mgf.getSpecularTransmission().getRoughness());
        expectDoubleEq(0.2, scene.materials[0]!.mgf.getSpecularTransmission().getValue());
    });

    // ed: "using the current color to determine the spectral characteristics".
    // By default the lumens become watts through the efficacy of the color (the
    // "ed" page, owner decision D6); with the option off, through the white
    // efficacy of the color space
    it("emittanceByColorEfficacyOption", () => {
        const scene = read(TRIANGLE + "c green =\n cxy .3 .6\n" + "m lamp =\n c green\n ed 100\nf a b c\n");
        expect(scene.materials.length).toBe(1);
        const lamp = scene.materials[0]!;
        const greenEfficacyInLumensPerWatt = lamp.mgf
            .getDiffuseEmission()
            .getColor()
            .withRepresentation(MgfColor.EFFICACY_IS_SET)
            .getEfficacyInLumensPerWatt();

        const converter = new MgfMaterialConverter();
        expect(converter.isEmittanceByColorEfficacy()).toBe(true);
        const byColor = convert(converter, lamp);
        converter.setEmittanceByColorEfficacy(false);
        const byWhite = convert(converter, lamp);
        const white = byWhite.getEmission()!.getDiffuse();
        const own = byColor.getEmission()!.getDiffuse();
        expectNear(
            white.getG() * whiteEfficacyInLumensPerWatt(),
            own.getG() * greenEfficacyInLumensPerWatt,
            1e-9 * white.getG() * whiteEfficacyInLumensPerWatt(),
        );
        expect(own.getG()).toBeLessThan(white.getG());
    });

    // rs: roughness 0.1 is the Phong exponent (0.6/0.1)^2 = 36 by default, and
    // 2/0.1^2 = 200 with the MGF notes' conversion (MGF application notes)
    it("mgfNotesPhongExponentOption", () => {
        const scene = read(materialOnTriangle(" c\n rs .5 .1\n"));
        expect(scene.materials.length).toBe(1);
        const converter = new MgfMaterialConverter();
        expectNear(36.0, convert(converter, scene.materials[0]!).getReflection()!.getExponent(), 1e-9);
        converter.setMgfNotesPhongExponent(true);
        expectNear(200.0, convert(converter, scene.materials[0]!).getReflection()!.getExponent(), 1e-9);
    });

    // Monochrome conversion (RenderPark's --monochrome): every lobe becomes the
    // gray of its color in the color space, as RenderPark's original user guide
    // describes the option
    it("monochromeOption", () => {
        const scene = read(TRIANGLE + "c green =\n cxy .3 .6\n" + "m paint =\n c green\n rd .4\n rs .2 .1\nf a b c\n");
        expect(scene.materials.length).toBe(1);
        const converter = new MgfMaterialConverter();
        expect(converter.isMonochrome()).toBe(false);
        const colored = convert(converter, scene.materials[0]!);
        converter.setMonochrome(true);
        const gray = convert(converter, scene.materials[0]!);

        const coloredDiffuse = colored.getReflection()!.getDiffuse();
        expect(coloredDiffuse.getG() - coloredDiffuse.getR()).toBeGreaterThan(0.01);
        const diffuse = gray.getReflection()!.getDiffuse();
        const specular = gray.getReflection()!.getNonDiffuse();
        expect(diffuse.getR()).toBe(diffuse.getG());
        expect(diffuse.getG()).toBe(diffuse.getB());
        expect(diffuse.getR()).toBeGreaterThan(0.0);
        expect(specular.getR()).toBe(specular.getG());
        expect(specular.getG()).toBe(specular.getB());
        expect(specular.getR()).toBeGreaterThan(0.0);
    });
});
