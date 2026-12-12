// Port of java/base/src/test/vsdk/toolkit/io/geometry/doom/DoomDemoPersistenceTest.java
import { describe, expect, it } from "vitest";
import { IOException } from "java/io/IOException.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { DoomDemoPersistence } from "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.js";
import { DoomDemo } from "vsdk/toolkit/physics/doom/DoomDemo.js";
import { DoomTicCommand } from "vsdk/toolkit/physics/doom/DoomTicCommand.js";

const MARKER = DoomDemoPersistence.END_MARKER;

function read(values: number[]): DoomDemo | null {
    const bytes = Uint8Array.from(values.map((value) => value & 0xff));
    return DoomDemoPersistence.importDemo(FilePersistenceElement.ofBytes(bytes), bytes.length);
}

/**
The demos of the Doom engine: headers of Doom 1.9 (13 bytes), of the long
tics (version 111) and of the demos before Doom 1.4 (7 bytes), each tic with
the commands of the players in the game, and the end marker.
*/
describe("DoomDemoPersistenceTest", () => {
    it("given_demoOfDoom19_when_read_then_itsHeaderAndCommands", () => {
        // Arrange: E1M5 at skill 3, the player 1 alone, 2 tics: running forward turning left, and use
        const bytes = [
            109,
            3,
            1,
            5,
            0,
            0,
            0,
            0,
            0,
            1,
            0,
            0,
            0,
            0x32,
            0xf8,
            0x05,
            0x01,
            0,
            0,
            0,
            DoomTicCommand.USE,
            MARKER,
        ];

        // Action
        const demo = read(bytes)!;

        // Assert
        expect(demo.getVersion()).toBe(109);
        expect(demo.getSkill()).toBe(3);
        expect(demo.getMapName(true)).toBe("E1M5");
        expect(demo.getMapName(false)).toBe("MAP05");
        expect(demo.getConsolePlayer()).toBe(0);
        expect(demo.isPlaying(0)).toBe(true);
        expect(demo.isPlaying(1)).toBe(false);
        expect(demo.getPlayerCount()).toBe(1);
        expect(demo.getTicCount()).toBe(2);
        const first = demo.getCommand(0, 0);
        expect(first.getForwardMove()).toBe(0x32);
        expect(first.getSideMove()).toBe(-8);
        expect(first.getTurn()).toBe(0x0500);
        expect(first.isAttacking()).toBe(true);
        expect(demo.getCommand(1, 0).isUsing()).toBe(true);
    });

    it("given_twoPlayersAndLongTics_when_read_then_commandsOfEachPlayerInEachTic", () => {
        // Arrange: the players 1 and 3, the view of the player 3, turns of 16 bits
        const bytes = [
            DoomDemo.LONG_TICS_VERSION,
            2,
            1,
            1,
            1,
            0,
            0,
            0,
            2,
            1,
            0,
            1,
            0,
            0x19,
            0,
            0x34,
            0x12,
            0,
            0xe7,
            0,
            0xcc,
            0xff,
            0,
            MARKER,
        ];

        // Action
        const demo = read(bytes)!;

        // Assert
        expect(demo.getPlayerCount()).toBe(2);
        expect(demo.getTicCount()).toBe(1);
        expect(demo.getDeathmatch()).toBe(1);
        expect(demo.getPlayerIndex(2)).toBe(1);
        expect(demo.getCommand(0, 0).getTurn()).toBe(0x1234);
        expect(demo.getCommand(0, 1).getForwardMove()).toBe(-0x19);
        expect(demo.getCommand(0, 1).getTurn()).toBe(-0x34);
    });

    it("given_demoBeforeDoom14_when_read_then_noVersionNorOptions", () => {
        // Arrange
        const bytes = [2, 1, 3, 1, 0, 0, 0, 0x19, 0, 0, 0, MARKER];

        // Action
        const demo = read(bytes)!;

        // Assert
        expect(demo.getVersion()).toBe(DoomDemo.NO_VERSION);
        expect(demo.getSkill()).toBe(2);
        expect(demo.getMapName(true)).toBe("E1M3");
        expect(demo.getTicCount()).toBe(1);
    });

    it("given_bytesAfterTheEndMarker_when_read_then_theDemoEndsAtTheMarker", () => {
        // Arrange: 1 tic, the marker and 4 more bytes
        const bytes = [109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0x19, 0, 0, 0, MARKER, 1, 2, 3, 4];

        // Action
        const demo = read(bytes)!;

        // Assert
        expect(demo.getTicCount()).toBe(1);
    });

    it("given_otherEngineOrNoMarkerOrNobody_when_read_then_nullOrFails", () => {
        // Arrange
        const otherEngine = [202, 3, 1, 1, MARKER];
        const noMarker = [109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0x19, 0, 0, 0, 0x19];
        const nobody = [109, 3, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, MARKER];

        // Action and assert
        expect(read(otherEngine)).toBeNull();
        expect(() => read(noMarker)).toThrow(IOException);
        expect(() => read(nobody)).toThrow(IOException);
    });
});
