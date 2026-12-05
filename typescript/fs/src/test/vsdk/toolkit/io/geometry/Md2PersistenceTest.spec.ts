// Port of java/base/src/test/vsdk/toolkit/io/geometry/Md2PersistenceTest.java.
// The TypeScript reader takes the bytes of the model and the decoded skin, so
// the file reading of the Java test is done here with node:fs, and the skin
// is given as an image or as null.
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { Md2Mesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/Md2Mesh";
import { Md2Persistence } from "@vitral/base/vsdk/toolkit/io/geometry/Md2Persistence";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/RGBImageUncompressed";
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
        expect(mesh.numVertices).toBe(365);
        expect(mesh.texCoords).toHaveLength(2 * 307);
        expect(mesh.triangles).toHaveLength(2 * 634);
        expect(mesh.frameVertices).toHaveLength(198);
        expect(mesh.frameNames).toHaveLength(198);
        expect(mesh.glCmdVertIndexStrip).toHaveLength(32);
        expect(mesh.glCmdTexCoordsFan).toHaveLength(208);
        expect(mesh.skins).toHaveLength(1);
        expect(mesh.skins![0]).toBe(skin);
    });

    it("given_smallModel_when_reading_then_decodesEachPart", () => {
        // 1. Arrange
        const model = smallModel(1);

        // Action
        const mesh = read(model, null);

        // Assert
        expect(mesh.skinNames).toEqual(["models/skin.pcx"]);
        expect(Array.from(mesh.texCoords!)).toEqual([-0.25, 0.5, 1, 2]);
        expect(mesh.triangles).toEqual([
            [0, 1, 65535],
            [1, 0, 1],
        ]);
        expect(mesh.frameNames).toEqual(["stand01"]);
        expect(Array.from(mesh.frameVertices[0]!)).toEqual([11, 4, 126.5, 10, 0, -1]);
        expect(Array.from(mesh.frameNormalIndices[0]!)).toEqual([7, 161]);
        expect(Array.from(mesh.glCmdTexCoordsStrip[0]!)).toEqual([0.25, 0.5, 0.75, 1]);
        expect(Array.from(mesh.glCmdVertIndexStrip[0]!)).toEqual([0, 1]);
        expect(Array.from(mesh.glCmdVertIndexFan[0]!)).toEqual([1]);
        expect(mesh.skins).toHaveLength(1);
        expect(mesh.skins![0]).toBeUndefined();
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
