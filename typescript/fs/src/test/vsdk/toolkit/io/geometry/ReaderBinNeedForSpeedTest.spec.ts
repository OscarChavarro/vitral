// Port of java/base/src/test/vsdk/toolkit/io/geometry/ReaderBinNeedForSpeedTest.java
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import type { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import type { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageUncompressed";
import type { RGBAPixel } from "@vitral/base/vsdk/toolkit/media/image/RGBAPixel";
import { File } from "../../../../../main/java/io/File.js";
import { EnvironmentPersistence } from "../../../../../main/vsdk/toolkit/io/geometry/EnvironmentPersistence.js";
import { ReaderBinNeedForSpeed } from "../../../../../main/vsdk/toolkit/io/geometry/ReaderBinNeedForSpeed.js";
import { TEMP_DIR } from "../../ReaderTestPaths.js";

const FILL = 0x11111111;
const FILE_START = 0x00134002;
const PART_TABLE = 0x00134003;
const SECOND_TABLE = 0x00134004;
const PART = 0x00134011;
const PART_START = 0x0012f800;
const TEXTURES = 0x00134012;
const MESH_SIZES = 0x00134900;
const VERTICES = 0x00134b01;
const BIT_MASKS = 0x00134b02;
const TRIANGLES = 0x00134b03;
const UNKNOWN_4 = 0x00134017;
const YELLOW_TEXTURE = 0xa2bf8e18;
const HEADLIGHT = "PEUGOT_KIT00_HEADLIGHT_A";

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

/** Little endian words, floats, shorts and names. */
class NfsFile {
    private readonly bytes: number[] = [];

    public words(...values: number[]): NfsFile {
        for (const value of values) {
            for (let i = 0; i < 4; i++) {
                this.bytes.push((value >>> (8 * i)) & 0xff);
            }
        }
        return this;
    }

    public floats(...values: number[]): NfsFile {
        const view = new DataView(new ArrayBuffer(4));
        for (const value of values) {
            view.setFloat32(0, value);
            this.words(view.getUint32(0));
        }
        return this;
    }

    public shorts(...values: number[]): NfsFile {
        for (const value of values) {
            this.bytes.push(value & 0xff, (value >> 8) & 0xff);
        }
        return this;
    }

    /** A 28-byte field and its separator. */
    public name(name: string): NfsFile {
        const field = new Uint8Array(29);
        field.set(new TextEncoder().encode(name));
        this.bytes.push(...field);
        return this;
    }

    public static header(numParts: number, tableSize: number): NfsFile {
        const file = new NfsFile().words(
            0x80134000,
            4096,
            1,
            2,
            3,
            4,
            FILE_START,
            128,
            5,
            6,
            7,
            numParts,
            0xabcd,
            PART_TABLE,
            8 * tableSize,
        );
        for (let i = 0; i < tableSize; i++) {
            file.words(100 + i, i === 1 ? 9 : 0);
        }
        return file.words(SECOND_TABLE, 16, 1, 2, 3, 4);
    }

    /** The part up to its vertices. */
    public partStart(name: string, numVertices: number, numTriangles: number, ...textures: number[]): NfsFile {
        this.words(PART, 77, PART_START, 5, PART_START, 0).name(name);
        this.words(TEXTURES, 8 * textures.length);
        for (const texture of textures) {
            this.words(texture, 0);
        }
        return this.words(
            0xdead,
            MESH_SIZES,
            40,
            FILL,
            FILL,
            1,
            2,
            3,
            4,
            5,
            6,
            7,
            8,
            9,
            numTriangles,
            0,
            0,
            0,
            numVertices,
            0,
            0,
        );
    }

    /** A part whose vertices i are at (i, 2i, 3i), with normal z. */
    public part(name: string, numVertices: number, triangles: number[], ...textures: number[]): NfsFile {
        this.partStart(name, numVertices, triangles.length / 3, ...textures);
        this.words(VERTICES, 36 * numVertices, FILL);
        for (let i = 0; i < numVertices; i++) {
            this.floats(i, 2 * i, 3 * i, 0, 0, 1)
                .words(0x00ff00ff)
                .floats(0.25, 0.75);
        }
        this.words(BIT_MASKS, 30 * textures.length, FILL);
        for (let i = 0; i < Math.max(15 * textures.length, 1); i++) {
            this.words(i);
        }
        this.words(0x1234, TRIANGLES, 2 * triangles.length, FILL).shorts(...triangles);
        if (triangles.length % 2 !== 0) {
            this.shorts(0);
        }
        return this.words(UNKNOWN_4, 12, FILL, 1, 2, 3, 0x99);
    }

    public toBytes(): Uint8Array {
        return new Uint8Array(this.bytes);
    }
}

function fan(numTriangles: number): number[] {
    const triangles: number[] = [];

    for (let i = 0; i < numTriangles; i++) {
        triangles.push(0, i + 1, i + 2);
    }
    return triangles;
}

/** A body with one texture, and the headlight with three. */
function carFile(): Uint8Array {
    return NfsFile.header(3, 3)
        .part("BODY", 4, [0, 1, 2, 0, 2, 3], YELLOW_TEXTURE)
        .part(HEADLIGHT, 287, fan(285), 7, 8, 0x5dd503ad)
        .toBytes();
}

function importBytes(bytes: Uint8Array): SimpleScene {
    const file = TEMP_DIR + "reader_nfs_" + process.pid + ".bin";
    const scene = new SimpleScene();

    fs.writeFileSync(file, bytes);
    try {
        EnvironmentPersistence.importEnvironment(new File(file), scene);
    } finally {
        fs.rmSync(file, { force: true });
    }
    return scene;
}

function pixel(body: SimpleBody, texture: number): RGBAPixel {
    return ((body.getGeometry() as TriangleMesh).getTextures()![texture] as RGBAImageUncompressed).getPixel(1, 1);
}

describe("ReaderBinNeedForSpeedTest", () => {
    it("given_carWithTwoParts_when_importing_then_readsTheirMeshes", () => {
        // 1. Arrange
        const given = new RGBAImageUncompressed();
        given.init(2, 2);
        const images = new ArrayList<RGBAImageUncompressed>();
        images.add(given);
        const ids = new ArrayList<number>();
        ids.add(8);
        ReaderBinNeedForSpeed.setTextures(images, ids, null);
        let scene: SimpleScene;

        // Action
        try {
            scene = importBytes(carFile());
        } finally {
            ReaderBinNeedForSpeed.setTextures(null, null, null);
        }

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(2);
        const body = scene.getSimpleBodies().get(0);
        const mesh = body.getGeometry() as TriangleMesh;
        expect(body.getName()).toBe("BODY");
        expect(body.getMaterial()!.getDiffuse().g()).toBe(0.9);
        expect(body.getMaterial()!.isDoubleSided()).toBe(true);
        expect(Array.from(mesh.getVertexPositions()!)).toEqual([0, 0, 0, 1, 2, 3, 2, 4, 6, 3, 6, 9]);
        expect(mesh.getVertexNormals()![5]).toBe(1.0);
        expect(Array.from(mesh.getVertexUvs()!.subarray(0, 2))).toEqual([0.25, 0.25]);
        expect(Array.from(mesh.getTriangleIndexes()!)).toEqual([0, 1, 2, 0, 2, 3]);
        expect(mesh.getTextureRanges()).toEqual([[2, 1]]);
        expect(mesh.getMaterialRanges()).toEqual([[2, 0]]);
        const yellow = pixel(body, 0);
        expect([yellow.getR(), yellow.getG(), yellow.getB()]).toEqual([-1, -1, 0]);

        const headlight = scene.getSimpleBodies().get(1);
        const lights = headlight.getGeometry() as TriangleMesh;
        expect(headlight.getName()).toBe(HEADLIGHT);
        expect(lights.getTriangleIndexes()).toHaveLength(3 * 285);
        expect(Array.from(lights.getTriangleIndexes()!.subarray(3 * 284))).toEqual([0, 285, 286]);
        expect(lights.getTextureRanges()).toEqual([
            [1, 2],
            [143, 1],
            [285, 3],
        ]);
        expect(lights.getTextures()![1]).toBe(given);
        expect(pixel(headlight, 2).getG()).toBe(-1);
        expect(pixel(headlight, 2).getR()).toBe(0);
    });

    it("given_missingTextureIds_when_classifyingTheirColor_then_choosesKnownColors", () => {
        // 1. Arrange
        const ids = [0x5dd503ad, 0x96d34d66, 0x18e440e0, 0x71abc1b9, YELLOW_TEXTURE, 1];
        const colors = [
            [0, 255, 0],
            [0, 0, 255],
            [255, 255, 0],
            [0, 255, 255],
            [255, 255, 0],
            [255, 255, 255],
        ];

        ids.forEach((id, i) => {
            // Action
            const p = ReaderBinNeedForSpeed.classifyTextureColor(id);

            // Assert
            expect([p.getR() & 0xff, p.getG() & 0xff, p.getB() & 0xff, p.getA() & 0xff], "id " + i).toEqual([
                ...colors[i]!,
                255,
            ]);
        });
    });

    it("given_fileThatEndsBeforeItsParts_when_importing_then_readsTheParts", () => {
        // 1. Arrange
        const file = NfsFile.header(2, 2).part("WHEEL", 3, [0, 1, 2]).toBytes();
        const withoutTail = file.slice(0, file.length - 4);

        // Action
        const scene = importBytes(withoutTail);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        const mesh = scene.getSimpleBodies().get(0).getGeometry() as TriangleMesh;
        expect(mesh.getTextures()).toBeNull();
        expect(Array.from(mesh.getTriangleIndexes()!)).toEqual([0, 1, 2]);
    });

    it("given_wrongFiles_when_importing_then_throws", () => {
        // 1. Arrange
        const one = [0, 1, 2];
        const files = [
            new NfsFile().words(1, 2, 3, 4, 5, 6, 7, 128).toBytes(),
            new NfsFile().words(1, 2, 3, 4, 5, 6, FILE_START, 64).toBytes(),
            NfsFile.header(2, 1).toBytes(),
            new NfsFile().words(1, 2, 3, 4, 5, 6, FILE_START, 128, 5, 6, 7, 1, PART_TABLE, 8, 1, 0, 77).toBytes(),
            NfsFile.header(1, 1).words(PART, PART_START, PART_START).toBytes(),
            NfsFile.header(1, 1).words(PART, PART_START, PART_START, 0).name("A").words(1).toBytes(),
            NfsFile.header(1, 1).words(PART, PART_START, PART_START, 0).name("B").words(TEXTURES, 8, 1, 2).toBytes(),
            NfsFile.header(1, 1).words(PART, PART_START, PART_START, 0).name("C").words(TEXTURES, 0).toBytes(),
            NfsFile.header(1, 1).partStart("D", 0, 1).words(VERTICES).toBytes(),
            NfsFile.header(1, 1)
                .partStart("E", 1, 1)
                .words(VERTICES, 36)
                .floats(0, 0, 0, 0, 0, 1, 0, 0, 0)
                .words(5)
                .toBytes(),
            NfsFile.header(1, 1)
                .partStart("F", 1, 1)
                .words(VERTICES, 36)
                .floats(0, 0, 0, 0, 0, 1, 0, 0, 0)
                .words(BIT_MASKS, 0, 1)
                .toBytes(),
            NfsFile.header(1, 1).part("G", 3, []).toBytes(),
            NfsFile.header(1, 1).part("H", 3, one).toBytes().slice(0, 300),
        ];
        const problems = [
            "bad header",
            "bad header",
            "does not match the header",
            "misses its second table",
            "part without start",
            "part A misses its texture list",
            "part B has a bad texture entry",
            "part C has no mesh",
            "part D has no vertices",
            "part E misses its bit masks",
            "part F has no triangles",
            "part G has no triangles",
            "ends inside a value",
        ];

        files.forEach((file, i) => {
            // Action
            const error = thrown(() => importBytes(file));

            // Assert
            expect(error, "case " + i).toBeInstanceOf(IOException);
            expect(error.message, "case " + i).toContain(problems[i]!);
        });
    });
});
