// Port of java/base/src/test/vsdk/toolkit/io/geometry/max3ds/Reader3dsTest.java
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { BufferedInputStream } from "@vitral/base/java/io/BufferedInputStream";
import { ByteArrayInputStream } from "@vitral/base/java/io/ByteArrayInputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import type { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { MonitoredPersistenceElement } from "@vitral/base/vsdk/toolkit/io/MonitoredPersistenceElement";
import type { PersistenceEvent } from "@vitral/base/vsdk/toolkit/io/PersistenceEvent";
import { PersistenceOperation } from "@vitral/base/vsdk/toolkit/io/PersistenceOperation";
import { Reader3ds as BaseReader3ds } from "@vitral/base/vsdk/toolkit/io/geometry/max3ds/Reader3ds";
import { File } from "../../../../../../main/java/io/File.js";
import { EnvironmentPersistence } from "../../../../../../main/vsdk/toolkit/io/geometry/EnvironmentPersistence.js";
import { Reader3ds } from "../../../../../../main/vsdk/toolkit/io/geometry/max3ds/Reader3ds.js";
import { VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";

const EPSILON = 1.0e-6;
const GEOMETRY_FOLDER = VITRAL_REPOSITORY_ROOT + "/etc/geometry";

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

//= 3DS file building =====================================================

function meshOf(scene: SimpleScene, body: number): TriangleMesh {
    return scene.getSimpleBodies().get(body).getGeometry() as TriangleMesh;
}

function concat(parts: Uint8Array[]): Uint8Array {
    const out = new Uint8Array(parts.reduce((size, part) => size + part.length, 0));
    let offset = 0;
    for (const part of parts) {
        out.set(part, offset);
        offset += part.length;
    }
    return out;
}

function chunk(id: number, ...parts: Uint8Array[]): Uint8Array {
    const content = concat(parts);
    const out = new Uint8Array(6 + content.length);
    const view = new DataView(out.buffer);
    view.setUint16(0, id, true);
    view.setInt32(2, 6 + content.length, true);
    out.set(content, 6);
    return out;
}

function word(value: number): Uint8Array {
    const out = new Uint8Array(2);
    new DataView(out.buffer).setUint16(0, value, true);
    return out;
}

function floats(...values: number[]): Uint8Array {
    const out = new Uint8Array(4 * values.length);
    const view = new DataView(out.buffer);
    values.forEach((value, i) => view.setFloat32(4 * i, value, true));
    return out;
}

function string(text: string): Uint8Array {
    return new TextEncoder().encode(text + "\0");
}

function main(...chunks: Uint8Array[]): Uint8Array {
    return chunk(0x4d4d, ...chunks);
}

function mesh(...chunks: Uint8Array[]): Uint8Array {
    return chunk(0x3d3d, ...chunks);
}

/** An object block with a triangle mesh made of the chunks. */
function objectBlock(name: string, ...chunks: Uint8Array[]): Uint8Array {
    return chunk(0x4000, string(name), chunk(0x4100, ...chunks));
}

function objectBlockOf(name: string, content: Uint8Array): Uint8Array {
    return chunk(0x4000, string(name), content);
}

/** Vertex i is at (i, 2i, 0). */
function vertices(count: number): Uint8Array {
    const values: number[] = [];
    for (let i = 0; i < count; i++) {
        values.push(i, 2 * i, 0);
    }
    return chunk(0x4110, word(count), floats(...values));
}

/** Vertex i has the coordinates (i, i + 0.5). */
function uvs(count: number): Uint8Array {
    const values: number[] = [];
    for (let i = 0; i < count; i++) {
        values.push(i, i + 0.5);
    }
    return chunk(0x4140, word(count), floats(...values));
}

function triangles(indexes: number[], ...subChunks: Uint8Array[]): Uint8Array {
    const faces: Uint8Array[] = [word(indexes.length / 3)];
    for (let i = 0; i < indexes.length; i += 3) {
        faces.push(word(indexes[i]!), word(indexes[i + 1]!), word(indexes[i + 2]!), word(7));
    }
    return chunk(0x4120, ...faces, ...subChunks);
}

function mapping(material: string, ...triangleNumbers: number[]): Uint8Array {
    return chunk(0x4130, string(material), word(triangleNumbers.length), ...triangleNumbers.map(word));
}

function percentage(id: number, value: number): Uint8Array {
    return chunk(id, chunk(0x0030, word(value)));
}

/**
Ambient as bytes, diffuse as floats, specular without a color, shininess
40, transparency over 100 %, two sided, a texture map, a bump map and a
second texture map.
*/
function material(name: string, texture: string): Uint8Array {
    return chunk(
        0xafff,
        chunk(0xa000, string(name)),
        chunk(0xa010, chunk(0x0011, new Uint8Array([255, 0, 0]))),
        chunk(0xa020, chunk(0x0010, floats(0.5, 0.5, 0.25))),
        chunk(0xa030),
        percentage(0xa040, 40),
        percentage(0xa050, 150),
        chunk(0xa081),
        chunk(0xa200, chunk(0x0030, word(100)), chunk(0xa300, string(texture))),
        chunk(0xa230, chunk(0xa300, string("BUMP.JPG"))),
        chunk(0xa33a, chunk(0xa300, string("SECOND.JPG"))),
        chunk(0xa087, floats(1)),
    );
}

describe("Reader3dsTest", () => {
    it("given_boxFile_when_importing_then_addsOneMeshWithTwelveTriangles", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const file = new File(GEOMETRY_FOLDER + "/box.3ds");

        // Action
        EnvironmentPersistence.importEnvironment(file, scene);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        const box = meshOf(scene, 0);
        expect(box.getNumVertices()).toBe(26);
        expect(box.getNumTriangles()).toBe(12);
        expect(box.getMaterials()).toBeNull();
        const minMax = box.getMinMax();
        expectCloseTo(minMax[0]!, -11.053442, 1.0e-5);
        expectCloseTo(minMax[5]!, 8.076481, 1.0e-5);
        expect(box.getVertexUvs()![0]).toBe(1.0);
    });

    it("given_meshWithMaterials_when_importing_then_ordersTrianglesByMaterial", () => {
        // 1. Arrange
        const file = main(
            mesh(
                material("red", "TRIVIAL.JPG"),
                objectBlock(
                    "quad",
                    vertices(4),
                    uvs(4),
                    triangles([0, 1, 2, 0, 2, 3], mapping("ghost", 0), mapping("red", 1)),
                ),
            ),
        );
        const scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(file), GEOMETRY_FOLDER, "quad.3ds", scene);

        // Assert
        const quad = meshOf(scene, 0);
        expect(Array.from(quad.getTriangleIndexes()!)).toEqual([0, 1, 2, 0, 2, 3]);
        expect(Array.from(quad.getVertexUvs()!)).toEqual([0, 0.5, 1, 1.5, 2, 2.5, 3, 3.5]);
        expect(quad.getMaterialRanges()).toEqual([
            [1, 0],
            [2, 1],
        ]);
        expect(quad.getTextureRanges()).toEqual([
            [1, 0],
            [2, 2],
        ]);

        const ghost = quad.getMaterials()![0]!;
        expectCloseTo(ghost.getDiffuse().g(), 0.9, EPSILON);

        const red = quad.getMaterials()![1]!;
        expect(red.getName()).toBe("red");
        expectCloseTo(red.getAmbient().r(), 1.0, EPSILON);
        expectCloseTo(red.getAmbient().g(), 0.0, EPSILON);
        expectCloseTo(red.getDiffuse().b(), 0.25, EPSILON);
        expectCloseTo(red.getSpecular().r(), 0.0, EPSILON);
        expect(red.getPhongExponent()).toBe(40.0);
        expectCloseTo(red.getOpacity(), 0.0, EPSILON);
        expect(red.isDoubleSided()).toBe(true);

        const textures = quad.getTextures()!;
        expect(textures[0]).toBeNull();
        expect(textures[1]!.getXSize()).toBeGreaterThan(0);
    });

    it("given_textureThatIsMissing_when_importing_then_usesATestPattern", () => {
        // 1. Arrange
        const file = main(
            mesh(
                material("stone", "MISSING.DDS"),
                objectBlock("triangle", vertices(3), uvs(3), triangles([0, 1, 2], mapping("stone", 0))),
            ),
        );
        const scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(file), GEOMETRY_FOLDER, "stone.3ds", scene);

        // Assert
        const texture = meshOf(scene, 0).getTextures()![0]!;
        expect(texture.getXSize()).toBe(64);
        expect(texture.getYSize()).toBe(64);
    });

    it("given_twoFiles_when_theSecondHasNoUvs_then_itsUvsAreZero", () => {
        // 1. Arrange
        const withUvs = main(mesh(objectBlock("a", vertices(3), uvs(3), triangles([0, 1, 2]))));
        const withoutUvs = main(mesh(objectBlock("b", vertices(3), triangles([0, 1, 2]))));
        const scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(withUvs), GEOMETRY_FOLDER, "a.3ds", scene);
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(withoutUvs), GEOMETRY_FOLDER, "b.3ds", scene);

        // Assert
        expect(meshOf(scene, 0).getVertexUvs()![2]).toBe(1.0);
        expect(Array.from(meshOf(scene, 1).getVertexUvs()!)).toEqual([0, 0, 0, 0, 0, 0]);
    });

    it("given_chunksThatAreNotGeometry_when_importing_then_skipsThem", () => {
        // 1. Arrange
        const file = main(
            chunk(0x0002, word(3)),
            mesh(
                chunk(0x2100, chunk(0x0011, new Uint8Array([1, 2, 3]))),
                objectBlockOf("light", chunk(0x4600, floats(1, 2, 3))),
                objectBlock("quad", chunk(0x4111, word(0)), vertices(3), triangles([0, 1, 2], chunk(0x4150, word(1)))),
            ),
            chunk(0xb000, new Uint8Array(10)),
        );
        const scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(file), GEOMETRY_FOLDER, "other.3ds", scene);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        expect(meshOf(scene, 0).getNumTriangles()).toBe(1);
    });

    it("given_fileShorterThanItsLength_when_importing_then_readsWhatItHas", () => {
        // 1. Arrange
        const file = main(mesh(objectBlock("a", vertices(3), triangles([0, 1, 2]))));
        new DataView(file.buffer).setInt32(2, file.length + 100, true);
        const scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(file), GEOMETRY_FOLDER, "short.3ds", scene);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
    });

    it("given_otherFormat_when_importing_then_throws", () => {
        // 1. Arrange
        const file = chunk(0x1234, word(0));

        // Action
        const error = thrown(() =>
            Reader3ds.importEnvironment(
                FilePersistenceElement.ofBytes(file),
                GEOMETRY_FOLDER,
                "other.bin",
                new SimpleScene(),
            ),
        );

        // Assert
        expect(error).toBeInstanceOf(IOException);
        expect(error.message).toContain("other.bin");
    });

    it("given_mappingOfAMissingTriangle_when_importing_then_throws", () => {
        // 1. Arrange
        const file = main(mesh(objectBlock("a", vertices(3), triangles([0, 1, 2], mapping("red", 0, 5)))));

        // Action
        const error = thrown(() =>
            Reader3ds.importEnvironment(
                FilePersistenceElement.ofBytes(file),
                GEOMETRY_FOLDER,
                "bad.3ds",
                new SimpleScene(),
            ),
        );

        // Assert
        expect(error).toBeInstanceOf(IOException);
        expect(error.message).toContain("triangle 5");
    });

    it("given_sampleFile_when_importingASequentialElement_then_matchesTheFile", () => {
        // 1. Arrange
        const file = new File(GEOMETRY_FOLDER + "/f17.3ds");
        const fromFile = new SimpleScene();
        const fromStream = new SimpleScene();
        const sequential = new FilePersistenceElement(
            new BufferedInputStream(
                new ByteArrayInputStream(new Uint8Array(fs.readFileSync(GEOMETRY_FOLDER + "/f17.3ds"))),
            ),
        );

        // Action
        EnvironmentPersistence.importEnvironment(file, fromFile);
        try {
            Reader3ds.importEnvironment(sequential, GEOMETRY_FOLDER, "f17.3ds", fromStream);
        } finally {
            sequential.close();
        }

        // Assert
        expect(sequential.isSeekable()).toBe(false);
        expect(Array.from(meshOf(fromStream, 0).getVertexPositions()!)).toEqual(
            Array.from(meshOf(fromFile, 0).getVertexPositions()!),
        );
        expect(meshOf(fromStream, 0).getNumTriangles()).toBe(76);
    });

    it("given_sampleFile_when_readingMonitored_then_labelsEachElement", () => {
        // 1. Arrange
        const events: PersistenceEvent[] = [];
        const scene = new SimpleScene();
        const source = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(new Uint8Array(fs.readFileSync(GEOMETRY_FOLDER + "/cow.3ds"))),
            (e) => events.push(e),
        );

        // Action
        try {
            BaseReader3ds.read(source, "cow.3ds", null, scene);
        } finally {
            source.close();
        }

        // Assert
        const labels = new Map<string, number>();
        for (const e of events) {
            if (e.getOperation() === PersistenceOperation.LABEL_START) {
                labels.set(e.getLabelName()!, (labels.get(e.getLabelName()!) ?? 0) + 1);
            }
        }
        expect(scene.getSimpleBodies().size()).toBe(6);
        expect(Array.from({ length: 6 }, (_, i) => scene.getSimpleBodies().get(i).getName())).toEqual([
            "objhide",
            "objutter",
            "objhoofs",
            "objface",
            "objhorns",
            "objtail",
        ]);
        expect(Object.fromEntries(labels)).toMatchObject({
            scene: 1,
            editor: 1,
            material: 7,
            object: 6,
            triangleMesh: 6,
            vertices: 6,
            vertex: 3100,
            faces: 6,
            face: 5804,
            materialMapping: 7,
        });
        expect(labels.has("texCoords")).toBe(false);
        expect(events.some((e) => e.getOperation() === PersistenceOperation.SKIP)).toBe(true);
        expect(events.some((e) => e.getError() !== null)).toBe(false);
        const last = events[events.length - 1]!;
        expect(last.getOperation()).toBe(PersistenceOperation.CLOSE);
        expect(last.getOffset()).toBe(121492);
    });

    it("given_smallFile_when_readingMonitored_then_labelsNestEachChunk", () => {
        // 1. Arrange
        const labels: string[] = [];
        const depths = new Map<number, number>();
        const file = main(
            mesh(chunk(0x2100, word(1)), objectBlock("a", vertices(1), triangles([0, 0, 0], mapping("red", 0)))),
        );
        const source = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(file), (e) => {
            if (e.getOperation() === PersistenceOperation.LABEL_START) {
                const depth = e.getParentLabelId() < 0 ? 0 : depths.get(e.getParentLabelId())! + 1;
                depths.set(e.getLabelId(), depth);
                const type = e.getLabelType()!;
                labels.push(
                    "  ".repeat(depth) +
                        e.getLabelName() +
                        ":" +
                        type.substring(type.lastIndexOf(".") + 1) +
                        "@" +
                        e.getOffset(),
                );
            }
        });

        // Action
        BaseReader3ds.read(source, "small.3ds", null, new SimpleScene());

        // Assert
        expect(labels).toEqual([
            "chunk:_Reader3dsChunk@0",
            "  header:_Reader3dsChunk@0",
            "  scene:SimpleScene@6",
            "    chunk:_Reader3dsChunk@6",
            "      header:_Reader3dsChunk@6",
            "      editor:SimpleScene@12",
            "        chunk:_Reader3dsChunk@12",
            "          header:_Reader3dsChunk@12",
            "        chunk:_Reader3dsChunk@20",
            "          header:_Reader3dsChunk@20",
            "          object:SimpleBody@26",
            "            chunk:_Reader3dsChunk@28",
            "              header:_Reader3dsChunk@28",
            "              triangleMesh:TriangleMesh@34",
            "                chunk:_Reader3dsChunk@34",
            "                  header:_Reader3dsChunk@34",
            "                  vertices:Vector3Dd[]@40",
            "                    vertex:Vector3Dd@42",
            "                chunk:_Reader3dsChunk@54",
            "                  header:_Reader3dsChunk@54",
            "                  faces:int[][]@60",
            "                    face:int[]@62",
            "                    chunk:_Reader3dsChunk@70",
            "                      header:_Reader3dsChunk@70",
            "                      materialMapping:_Reader3dsMaterialMapping@76",
        ]);
    });
});
