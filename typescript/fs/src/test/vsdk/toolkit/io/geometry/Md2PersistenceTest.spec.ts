// Port of java/base/src/test/vsdk/toolkit/io/geometry/Md2PersistenceTest.java.
// The TypeScript reader takes the bytes of the model and the decoded skin, so
// the file reading of the Java test is done here with node:fs, and the skin
// is given as an image or as null.
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { Md2Mesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/Md2Mesh";
import { Md2Persistence } from "@vitral/base/vsdk/toolkit/io/geometry/Md2Persistence";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { MonitoredPersistenceElement } from "@vitral/base/vsdk/toolkit/io/MonitoredPersistenceElement";
import { PersistenceOperation } from "@vitral/base/vsdk/toolkit/io/PersistenceOperation";
import type { PersistenceEvent } from "@vitral/base/vsdk/toolkit/io/PersistenceEvent";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import { VITRAL_REPOSITORY_ROOT } from "../../ReaderTestPaths.js";

const MD2_FOLDER = VITRAL_REPOSITORY_ROOT + "/etc/md2/";

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

/**
A model of one skin of 32x32, two texture coordinates, one triangle, one
frame of two vertices, a triangle strip and a fan.
*/
function smallModel(numSkins: number): Uint8Array {
    const bytes = new Uint8Array(256);
    const data = new DataView(bytes.buffer);
    let at = 0;
    const putInt = (value: number): void => {
        data.setInt32(at, value, true);
        at += 4;
    };
    const putShort = (value: number): void => {
        data.setInt16(at, value, true);
        at += 2;
    };
    const putFloat = (value: number): void => {
        data.setFloat32(at, value, true);
        at += 4;
    };
    const putName = (name: string, size: number): void => {
        bytes.set(new TextEncoder().encode(name), at);
        at += size;
    };
    const skins = 68;
    const texCoords = skins + 64 * numSkins;
    const triangles = texCoords + 8;
    const frames = triangles + 12;
    const commands = frames + 48;

    [844121161, 8, 32, 32, 48, numSkins, 2, 2, 1, 9, 1, skins, texCoords, triangles, frames, commands, 256].forEach(
        putInt,
    );
    for (let i = 0; i < numSkins; i++) {
        putName("models/skin.pcx", 64);
    }
    [-8, 16, 32, 64].forEach(putShort);
    [0, 1, -1, 1, 0, 1].forEach(putShort);
    [1, 2, 0.5, 10, 0, -1].forEach(putFloat);
    putName("stand01", 16);
    bytes.set([1, 2, 255, 7, 0, 0, 0, 161], at);
    at += 8;
    putInt(2);
    putFloat(0.25);
    putFloat(0.5);
    putInt(0);
    putFloat(0.75);
    putFloat(1);
    putInt(1);
    putInt(-1);
    putFloat(0);
    putFloat(0);
    putInt(1);
    putInt(0);
    return bytes.slice(0, at);
}

function read(model: Uint8Array, texture: RGBImageUncompressed | null): Md2Mesh {
    const mesh = new Md2Mesh();

    expect(new Md2Persistence().read(model, texture, mesh)).toBe(true);
    return mesh;
}

describe("Md2PersistenceTest", () => {
    it("given_sampleModel_when_reading_then_hasItsFramesAndCommands", () => {
        // 1. Arrange
        const mesh = new Md2Mesh();
        const skin = new RGBImageUncompressed();
        skin.init(4, 4);

        // Action
        const isRead = new Md2Persistence().read(fs.readFileSync(MD2_FOLDER + "samourai.md2"), skin, mesh, 2.0);

        // Assert
        expect(isRead).toBe(true);
        expect(mesh.getNumVertices()).toBe(365);
        expect(mesh.getTexCoords()).toHaveLength(2 * 307);
        expect(mesh.getTriangles()).toHaveLength(2 * 634);
        expect(mesh.getFrameVertices()).toHaveLength(198);
        expect(mesh.getFrameNames()).toHaveLength(198);
        expect(mesh.getGlCmdVertIndexStrip()).toHaveLength(32);
        expect(mesh.getGlCmdTexCoordsFan()).toHaveLength(208);
        expect(mesh.getSkins()).toHaveLength(1);
        expect(mesh.getSkins()![0]).toBe(skin);
    });

    it("given_sampleModel_when_readingMonitored_then_reportsEachFieldOnce", () => {
        // 1. Arrange
        const events: PersistenceEvent[] = [];
        const mesh = new Md2Mesh();
        const source = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(fs.readFileSync(MD2_FOLDER + "samourai.md2")),
            (e) => events.push(e),
        );

        // Action
        const isRead = new Md2Persistence().read(source, null, mesh);
        source.close();

        // Assert
        expect(isRead).toBe(true);
        const reads = new Map<string, number>();
        const labels = new Map<string, number>();
        for (const e of events) {
            if (e.getOperation() === PersistenceOperation.READ) {
                reads.set(e.getDataType(), (reads.get(e.getDataType()) ?? 0) + 1);
            } else if (e.getOperation() === PersistenceOperation.LABEL_START) {
                labels.set(e.getLabelName()!, (labels.get(e.getLabelName()!) ?? 0) + 1);
            }
        }
        const commands = mesh.getGlCmdVertIndexStrip().length + mesh.getGlCmdVertIndexFan().length;
        const commandVertices = [...mesh.getGlCmdVertIndexStrip(), ...mesh.getGlCmdVertIndexFan()].reduce(
            (sum, c) => sum + c.length,
            0,
        );
        expect(commands + 3 * commandVertices + 1).toBe(3583);
        expect(Object.fromEntries(reads)).toEqual({
            INT32: 17 + commands + 1 + commandVertices,
            INT16: 2 * 307,
            UINT16: 2 * 634 * 3,
            FLOAT32: 198 * 6 + 2 * commandVertices,
            FIXED_ASCII_STRING: 198,
            UINT8: 198 * 365 * 4,
        });
        expect(Object.fromEntries(labels)).toEqual({
            header: 1,
            skinNames: 1,
            texCoords: 1,
            texCoord: 307,
            triangles: 1,
            triangle: 634,
            vertexIndices: 634,
            texCoordIndices: 634,
            frames: 1,
            frame: 198,
            scale: 198,
            translate: 198,
            name: 198,
            vertices: 198,
            vertex: 198 * 365,
            glCommands: 1,
            glCommand: commands + 1,
        });
        expect(events.filter((e) => e.getOperation() === PersistenceOperation.SEEK)).toHaveLength(6);
        expect(events.some((e) => e.getError() !== null || e.getOperation() === PersistenceOperation.SKIP)).toBe(false);
        expect(events[events.length - 1]!.getOperation()).toBe(PersistenceOperation.CLOSE);
        expect(events[events.length - 1]!.getOffset()).toBe(320236);
    });

    it("given_smallModel_when_readingMonitored_then_labelsNestEachPart", () => {
        // 1. Arrange
        const labels: string[] = [];
        const depths = new Map<number, number>();
        const source = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(smallModel(1)), (e) => {
            if (e.getOperation() === PersistenceOperation.LABEL_START) {
                const depth = e.getParentLabelId() < 0 ? 0 : depths.get(e.getParentLabelId())! + 1;
                depths.set(e.getLabelId(), depth);
                labels.push(
                    "  ".repeat(depth) +
                        String(e.getLabelName()) +
                        ":" +
                        String(e.getLabelType()) +
                        "@" +
                        String(e.getOffset()),
                );
            }
        });

        // Action
        new Md2Persistence().read(source, null, new Md2Mesh());

        // Assert
        expect(labels).toEqual([
            "header:vsdk.toolkit.environment.geometry.surface.Md2Mesh@0",
            "skinNames:java.lang.String[]@68",
            "  skinName:java.lang.String@68",
            "texCoords:vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd[]@132",
            "  texCoord:vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd@132",
            "  texCoord:vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd@136",
            "triangles:int[][]@140",
            "  triangle:int[][]@140",
            "    vertexIndices:int[]@140",
            "    texCoordIndices:int[]@146",
            "frames:Md2Frame[]@152",
            "  frame:Md2Frame@152",
            "    scale:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd@152",
            "    translate:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd@164",
            "    name:java.lang.String@176",
            "    vertices:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd[]@192",
            "      vertex:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd@192",
            "      vertex:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd@196",
            "glCommands:Md2GlCommand[]@200",
            "  glCommand:Md2GlCommand@200",
            "  glCommand:Md2GlCommand@228",
            "  glCommand:Md2GlCommand@244",
        ]);
    });

    it("given_smallModel_when_reading_then_decodesEachPart", () => {
        // 1. Arrange
        const model = smallModel(1);

        // Action
        const mesh = read(model, null);

        // Assert
        expect(mesh.getSkinNames()).toEqual(["models/skin.pcx"]);
        expect(Array.from(mesh.getTexCoords()!)).toEqual([-0.25, 0.5, 1, 2]);
        expect(mesh.getTriangles()).toEqual([
            [0, 1, 65535],
            [1, 0, 1],
        ]);
        expect(mesh.getFrameNames()).toEqual(["stand01"]);
        expect(Array.from(mesh.getFrameVertices()[0]!)).toEqual([11, 4, 126.5, 10, 0, -1]);
        expect(Array.from(mesh.getFrameNormalIndices()[0]!)).toEqual([7, 161]);
        expect(Array.from(mesh.getGlCmdTexCoordsStrip()[0]!)).toEqual([0.25, 0.5, 0.75, 1]);
        expect(Array.from(mesh.getGlCmdVertIndexStrip()[0]!)).toEqual([0, 1]);
        expect(Array.from(mesh.getGlCmdVertIndexFan()[0]!)).toEqual([1]);
        expect(mesh.getSkins()).toHaveLength(1);
        expect(mesh.getSkins()![0]).toBeUndefined();
    });

    it("given_otherFiles_when_reading_then_answersFalse", () => {
        // 1. Arrange
        const otherIdent = smallModel(1);
        otherIdent[0] = "X".charCodeAt(0);
        const otherVersion = smallModel(1);
        otherVersion[4] = 7;

        for (const model of [otherIdent, otherVersion]) {
            // Action
            const isRead = new Md2Persistence().read(model, null, new Md2Mesh(), 2.0);

            // Assert
            expect(isRead).toBe(false);
        }
    });

    it("given_truncatedFile_when_reading_then_throws", () => {
        // 1. Arrange
        const model = smallModel(1);
        const truncated = model.slice(0, model.length - 6);

        // Action
        const error = thrown(() => read(truncated, null));

        // Assert
        expect(error).toBeInstanceOf(IOException);
        expect(error.message).toContain("ends before its data");
    });
});
