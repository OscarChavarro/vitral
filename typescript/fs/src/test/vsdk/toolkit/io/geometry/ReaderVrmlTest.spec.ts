// Port of java/base/src/test/vsdk/toolkit/io/geometry/ReaderVrmlTest.java
import * as fs from "node:fs";
import * as zlib from "node:zlib";
import { describe, expect, it } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import type { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { File } from "../../../../../main/java/io/File.js";
import { ReaderVrml } from "../../../../../main/vsdk/toolkit/io/geometry/ReaderVrml.js";
import { TEMP_DIR } from "../../ReaderTestPaths.js";

const EPSILON = 1.0e-9;

const HEADER = "#VRML V2.0 utf8\n# a comment\n";

const FACE_SET =
    "IndexedFaceSet {\n" +
    "  solid FALSE\n" +
    "  coord Coordinate { point [ 0 0 0, 1 0 0, 1 1 0, 0 1 0, 0 0 1 ] }\n" +
    "  color Color { color [ 1 0 0, 0 1 0, 0 0 1, 1 1 0, 1 1 1 ] }\n" +
    "  coordIndex [ 0 1 2 3 -1, 0 1 4 -1 ]\n" +
    "  creaseAngle 0.5\n" +
    "}\n";

/** AssertJ `isCloseTo(expected, within(tolerance))`. */
function expectCloseTo(actual: number, expected: number, tolerance: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(tolerance);
}

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

function path(extension: string): string {
    return TEMP_DIR + "reader_vrml_" + process.pid + extension;
}

function importText(text: string): SimpleScene {
    const file = path(".wrl");
    const scene = new SimpleScene();

    fs.writeFileSync(file, text);
    try {
        ReaderVrml.importEnvironment(new File(file), scene);
    } finally {
        fs.rmSync(file, { force: true });
    }
    return scene;
}

function meshOf(scene: SimpleScene, body: number): TriangleMesh {
    return scene.getSimpleBodies().get(body).getGeometry() as TriangleMesh;
}

describe("ReaderVrmlTest", () => {
    it("given_rotatedShape_when_importing_then_addsItsMeshWithColors", () => {
        // 1. Arrange
        const text =
            HEADER +
            'WorldInfo { title "simple" info [ "a \\" # not a comment" ] }\n' +
            "Transform {\n" +
            "  rotation 0 0 1 1.5707963267948966\n" +
            "  children [ Shape {\n" +
            "    appearance Appearance { material Material { } }\n" +
            "    geometry " +
            FACE_SET +
            "  } ]\n" +
            "}\n";

        // Action
        const scene = importText(text);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        const mesh = meshOf(scene, 0);
        expect(mesh.getNumVertices()).toBe(5);
        expect(Array.from(mesh.getTriangleIndexes()!)).toEqual([0, 1, 2, 0, 2, 3, 0, 1, 4]);
        expect(mesh.getVertexColors()).toHaveLength(15);
        expect(mesh.getVertexNormals()).not.toBeNull();

        const x = scene
            .getSimpleBodies()
            .get(0)
            .getRotation()
            .multiply(new Vector3Dd(1, 0, 0));
        expectCloseTo(x.x(), 0.0, EPSILON);
        expectCloseTo(x.y(), 1.0, EPSILON);
    });

    it("given_gzipFile_when_importing_then_readsItsContent", () => {
        // 1. Arrange
        const file = path(".wrl.gz");
        fs.writeFileSync(file, zlib.gzipSync(HEADER + "Shape { geometry " + FACE_SET + "}\n"));
        const scene = new SimpleScene();

        // Action
        try {
            ReaderVrml.importEnvironment(new File(file), scene);
        } finally {
            fs.rmSync(file, { force: true });
        }

        // Assert
        expect(meshOf(scene, 0).getNumTriangles()).toBe(3);
    });

    it("given_nestedGroups_when_importing_then_placesEveryShape", () => {
        // 1. Arrange
        const text =
            HEADER +
            "PROTO Wheel [ field SFFloat radius 1 ] { Group { } }\n" +
            'EXTERNPROTO Far [ field SFFloat size ] "far.wrl"\n' +
            'EXTERNPROTO Near [ ] [ "near.wrl", "other.wrl" ]\n' +
            "DEF Root Transform {\n" +
            "  translation 1 2 3\n" +
            "  children [\n" +
            "    DEF Unit Shape { geometry " +
            FACE_SET +
            " }\n" +
            "    Group { children [\n" +
            "      Transform { translation 10 0 0 children USE Unit }\n" +
            "      Collision { children [ Shape { geometry Box { } } ] }\n" +
            "      Shape { }\n" +
            "      NULL\n" +
            "    ] }\n" +
            "    DEF Clock Script {\n" +
            "      eventIn SFTime tick\n" +
            "      eventOut SFBool done\n" +
            "      field SFNode target NULL\n" +
            '      url "clock.js"\n' +
            "      ROUTE Clock.done TO Clock.tick\n" +
            '      documentation "first line\nsecond line"\n' +
            "    }\n" +
            "  ]\n" +
            "}\n" +
            "ROUTE Clock.done TO Root.set_translation\n";

        // Action
        const scene = importText(text);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(2);
        const first = scene.getSimpleBodies().get(0);
        const second = scene.getSimpleBodies().get(1);
        expectCloseTo(first.getPosition().x(), 1, EPSILON);
        expectCloseTo(first.getPosition().z(), 3, EPSILON);
        expectCloseTo(second.getPosition().x(), 11, EPSILON);
        expect((second.getGeometry() as TriangleMesh).getNumTriangles()).toBe(3);
    });

    it("given_irregularPolygons_when_importing_then_keepsTheValidOnes", () => {
        // 1. Arrange
        const text =
            HEADER +
            "Shape { geometry IndexedFaceSet {\n" +
            "  coord Coordinate { point [ 0 0 0, 1 0 0, 1 1 0, 0 1 0 ] }\n" +
            "  colorPerVertex FALSE\n" +
            "  color Color { color [ 1 0 0, 0 1 0 ] }\n" +
            "  coordIndex [ 0 1 -1, 0 1 9 -1, 0 1 2 3 ]\n" +
            "} }\n" +
            "Shape { geometry IndexedFaceSet {\n" +
            "  coord Coordinate { point [ 0 0 0, 1 0 0, 1 1 0 ] }\n" +
            "  color Color { color [ 1 0 0 ] }\n" +
            "  coordIndex [ 0 1 2 ]\n" +
            "} }\n" +
            "Shape { geometry IndexedFaceSet {\n" +
            "  coord Coordinate { point [ 0 0 0, 1 0 0, 1 1 0 ] }\n" +
            "  color Color { color [ 1 0 0, 0 1 0, 0 0 1 ] }\n" +
            "  colorIndex [ 0 0 0 ]\n" +
            "  coordIndex [ 0 1 2 ]\n" +
            "} }\n" +
            "Shape { geometry IndexedFaceSet { } }\n";

        // Action
        const scene = importText(text);

        // Assert
        expect(Array.from(meshOf(scene, 0).getTriangleIndexes()!)).toEqual([0, 1, 2, 0, 2, 3]);
        expect(meshOf(scene, 0).getVertexColors()).toBeNull();
        expect(meshOf(scene, 1).getVertexColors()).toBeNull();
        expect(meshOf(scene, 2).getVertexColors()).toBeNull();
        expect(meshOf(scene, 3).getNumTriangles()).toBe(0);
    });

    it("given_wrongFiles_when_importing_then_throws", () => {
        // 1. Arrange
        const texts = [
            "Shape { }\n",
            HEADER + "Shape geometry\n",
            HEADER + "Transform { children USE Missing }\n",
            HEADER + "Transform { children [\n",
            HEADER + "Shape { geometry IndexedFaceSet { coord Coordinate { point [ a b ] } } }\n",
            HEADER + 'Shape { geometry IndexedFaceSet { coordIndex [ "x" ] } }\n',
            HEADER + "Transform { translation 1 2 3 { } }\n",
            HEADER + '"string" { }\n',
            HEADER + "ROUTE a.b FROM c.d\n",
        ];
        const problems = [
            "is not a VRML file",
            '"{" expected',
            "USE of a name",
            "ends inside a node",
            "value expected",
            "where a number is expected",
            "value expected",
            "node expected",
            '"TO" expected',
        ];

        texts.forEach((text, i) => {
            // Action
            const error = thrown(() => importText(text));

            // Assert
            expect(error, "case " + i).toBeInstanceOf(IOException);
            expect(error.message, "case " + i).toContain(problems[i]!);
        });
    });
});
