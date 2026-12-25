import { describe, expect, it } from "vitest";
import { Md2Mesh } from "vsdk/toolkit/environment/geometry/surface/Md2Mesh.js";
import { Md2Persistence } from "vsdk/toolkit/io/geometry/Md2Persistence.js";

const HEADER_SIZE = 68;
const FRAME_SIZE = 12 + 12 + 16 + 3 * 4;

/**
An MD2 file of three vertices and one frame, without skins, texture
coordinates or triangles, whose OpenGL commands are a fan, then a strip,
then the count of zero that ends them.
*/
function smallModel(): Uint8Array {
    const glCommandsSize = 4 + 3 * 12 + 4 + 3 * 12 + 4;
    const size = HEADER_SIZE + FRAME_SIZE + glCommandsSize;
    const view = new DataView(new ArrayBuffer(size));
    const header = [
        844121161,
        8,
        64,
        64,
        FRAME_SIZE,
        0,
        3,
        0,
        0,
        glCommandsSize / 4,
        1,
        HEADER_SIZE,
        HEADER_SIZE,
        HEADER_SIZE,
        HEADER_SIZE,
        HEADER_SIZE + FRAME_SIZE,
        size,
    ];
    header.forEach((value, i) => view.setInt32(4 * i, value, true));
    let offset = HEADER_SIZE;
    for (let k = 0; k < 3; k++) {
        view.setFloat32(offset + 4 * k, 1, true);
    }
    offset += FRAME_SIZE;
    const command = (count: number): void => {
        view.setInt32(offset, count, true);
        offset += 4;
        for (let i = 0; i < Math.abs(count); i++) {
            view.setFloat32(offset, 0, true);
            view.setFloat32(offset + 4, 0, true);
            view.setInt32(offset + 8, i, true);
            offset += 12;
        }
    };
    command(-3);
    command(3);
    command(0);
    return new Uint8Array(view.buffer);
}

describe("Md2PersistenceTest", () => {
    it("given_aFanThenAStrip_when_read_then_theOrderOfTheCommandsIsKept", () => {
        // 1. Arrange
        const mesh = new Md2Mesh();

        // Action
        const read = new Md2Persistence().read(smallModel(), null, mesh);

        // Assert
        expect(read).toBe(true);
        expect(mesh.getGlCmdIsStrip()).toEqual([false, true]);
        expect(mesh.getGlCmdVertIndexFan().length).toBe(1);
        expect(mesh.getGlCmdVertIndexStrip().length).toBe(1);
        expect(Array.from(mesh.getGlCmdVertIndexStrip()[0]!)).toEqual([0, 1, 2]);
    });
});
