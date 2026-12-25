import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomDemo } from "../../../physics/doom/DoomDemo.js";
import { DoomTicCommand } from "../../../physics/doom/DoomTicCommand.js";
import type { PersistenceElement } from "../../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.geometry.doom.DoomDemoPersistence`.

Reads the demos of the Doom engine (the DEMO* lumps, the .lmp files), as
G_DoPlayDemo and G_ReadDemoTiccmd read them. From Doom 1.4 the header has the
version, the skill, the episode, the map, deathmatch, respawn, fast, no
monsters, the player of the view and whether each of the 4 players plays;
before it, only the skill, the episode, the map and the players. Then each
tic has a command for each player that plays: the move forward and sideways
(signed bytes), the turn (the high byte of 16 bits, or the 16 bits with
DoomDemo.LONG_TICS_VERSION) and the buttons, until the byte END_MARKER.

As the reader reads each byte once, the number of commands follows from the
length of the lump, which in a demo of the engine ends with the END_MARKER: a
command that starts with the END_MARKER ends the demo there. What is out of
the reach of this reader is skipped: the bytes after the END_MARKER, and
every byte after the version of a demo of another engine.
*/
export class DoomDemoPersistence {
    public static readonly END_MARKER = 0x80;
    /// The first byte of the demos before Doom 1.4 is the skill, from 0 to this one
    public static readonly LAST_OLD_SKILL = 4;
    /// The version of Doom 1.4, the first one that the demos keep
    public static readonly FIRST_VERSION = 104;
    /// The bytes of the header before the players, from Doom 1.4 and before it
    public static readonly HEADER_SIZE = 9;
    public static readonly OLD_HEADER_SIZE = 3;

    private static readonly DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
    private static readonly PLAYERS_TYPE = "boolean[]";
    private static readonly COMMANDS_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand[]";
    private static readonly COMMAND_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand";

    private constructor() {}

    /**
    The demo of the next length bytes, or null when its version is not one of
    the Doom engine (from FIRST_VERSION to DoomDemo.LONG_TICS_VERSION, or a
    demo before Doom 1.4). Throws IOException when the lump can not be read,
    nobody plays or it does not end with the END_MARKER.
    */
    /// OWN (return): new object; the caller owns it
    public static importDemo(input: PersistenceElement, length: number): DoomDemo | null {
        if (length < 1) {
            throw new IOException("DoomDemoPersistence: the lump is empty");
        }
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const labelRef = input.startLabel(DoomDemoPersistence.DEMO_TYPE, "demo");
        try {
            return DoomDemoPersistence.importFields(input, length);
        } finally {
            input.endLabel(labelRef);
        }
    }

    /// OWN (return): new object; the caller owns it
    private static importFields(input: PersistenceElement, length: number): DoomDemo | null {
        const self = DoomDemoPersistence;
        // Before Doom 1.4 the first byte is the skill, and the demo keeps neither its version nor the options
        const version = input.readUInt8();
        if (version <= self.LAST_OLD_SKILL) {
            const episode = input.readUInt8();
            const map = input.readUInt8();
            const playing = self.importPlayers(input);
            const remaining = length - self.OLD_HEADER_SIZE - DoomDemo.MAXIMUM_PLAYERS;
            const commands = self.importCommands(input, remaining, self.countOf(playing), false);
            if (!self.endedAtTheMarker(remaining, commands.size(), self.countOf(playing), false)) {
                const endMarker = input.readUInt8();
                self.checkEndMarker(endMarker);
            }
            self.skipTheRest(input, self.restAfterTheEnd(remaining, commands.size(), false));
            return new DoomDemo(
                DoomDemo.NO_VERSION,
                version,
                episode,
                map,
                0,
                false,
                false,
                false,
                0,
                playing,
                commands,
            );
        }
        if (version < self.FIRST_VERSION || version > DoomDemo.LONG_TICS_VERSION) {
            // A demo of another engine (Heretic, Hexen, Boom, ...)
            input.skip(length - 1);
            return null;
        }
        const skill = input.readUInt8();
        const episode = input.readUInt8();
        const map = input.readUInt8();
        const deathmatch = input.readUInt8();
        const respawn = input.readUInt8();
        const fast = input.readUInt8();
        const noMonsters = input.readUInt8();
        const consolePlayer = input.readUInt8();
        const playing = self.importPlayers(input);
        const longTics = version === DoomDemo.LONG_TICS_VERSION;
        const remaining = length - self.HEADER_SIZE - DoomDemo.MAXIMUM_PLAYERS;
        const commands = self.importCommands(input, remaining, self.countOf(playing), longTics);
        if (!self.endedAtTheMarker(remaining, commands.size(), self.countOf(playing), longTics)) {
            const endMarker = input.readUInt8();
            self.checkEndMarker(endMarker);
        }
        self.skipTheRest(input, self.restAfterTheEnd(remaining, commands.size(), longTics));
        return new DoomDemo(
            version,
            skill,
            episode,
            map,
            deathmatch,
            respawn !== 0,
            fast !== 0,
            noMonsters !== 0,
            consolePlayer,
            playing,
            commands,
        );
    }

    private static importPlayers(input: PersistenceElement): boolean[] {
        const playing: boolean[] = [];
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const labelRef = input.startLabel(DoomDemoPersistence.PLAYERS_TYPE, "playersInGame");
        try {
            for (let i = 0; i < DoomDemo.MAXIMUM_PLAYERS; i++) {
                const inGame = input.readUInt8();
                playing.push(inGame !== 0);
            }
        } finally {
            input.endLabel(labelRef);
        }
        if (DoomDemoPersistence.countOf(playing) === 0) {
            throw new IOException("DoomDemoPersistence: nobody plays");
        }
        return playing;
    }

    /// BORROW: `playingRef`: valid during the call
    private static countOf(playingRef: readonly boolean[]): number {
        let count = 0;
        for (const inGame of playingRef) {
            count += inGame ? 1 : 0;
        }
        return count;
    }

    private static commandSize(longTics: boolean): number {
        return longTics ? 5 : 4;
    }

    /**
    The tics that fit in the remaining bytes before the END_MARKER
    */
    private static ticsOf(remaining: number, players: number, longTics: boolean): number {
        return Math.max(0, Math.trunc((remaining - 1) / (DoomDemoPersistence.commandSize(longTics) * players)));
    }

    /**
    Whether the commands read ended at a command that starts with the
    END_MARKER; else the END_MARKER follows them. Throws IOException when
    there is no room for it
    */
    private static endedAtTheMarker(
        remaining: number,
        commandCount: number,
        players: number,
        longTics: boolean,
    ): boolean {
        const self = DoomDemoPersistence;
        if (commandCount < self.ticsOf(remaining, players, longTics) * players) {
            return true;
        }
        if (commandCount * self.commandSize(longTics) >= remaining) {
            throw new IOException("DoomDemoPersistence: the lump ends before the end marker");
        }
        return false;
    }

    private static skipTheRest(input: PersistenceElement, count: number): void {
        if (count > 0) {
            input.skip(count);
        }
    }

    private static checkEndMarker(endMarker: number): void {
        if (endMarker !== DoomDemoPersistence.END_MARKER) {
            throw new IOException("DoomDemoPersistence: no end marker after the commands");
        }
    }

    /**
    The bytes after the END_MARKER
    */
    private static restAfterTheEnd(remaining: number, commandCount: number, longTics: boolean): number {
        return Math.max(0, remaining - commandCount * DoomDemoPersistence.commandSize(longTics) - 1);
    }

    /**
    The commands of the remaining bytes, up to a command that starts with the
    END_MARKER
    */
    private static importCommands(
        input: PersistenceElement,
        remaining: number,
        players: number,
        longTics: boolean,
    ): ArrayList<DoomTicCommand> {
        const self = DoomDemoPersistence;
        const tics = self.ticsOf(remaining, players, longTics);
        const commands = new ArrayList<DoomTicCommand>();
        let ended = false;
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const labelRef = input.startLabel(self.COMMANDS_TYPE, "commands");
        try {
            for (let i = 0; i < tics * players && !ended; i++) {
                /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
                const commandLabelRef = input.startLabel(self.COMMAND_TYPE, "command");
                try {
                    const forwardMove = input.readInt8();
                    ended = (forwardMove & 0xff) === self.END_MARKER;
                    if (!ended) {
                        const sideMove = input.readInt8();
                        const angleTurn = longTics ? input.readInt16LE() : (input.readUInt8() << 24) >> 16;
                        const buttons = input.readUInt8();
                        commands.add(new DoomTicCommand(forwardMove, sideMove, angleTurn, buttons));
                    }
                } finally {
                    input.endLabel(commandLabelRef);
                }
            }
        } finally {
            input.endLabel(labelRef);
        }
        if (commands.size() % players !== 0) {
            throw new IOException("DoomDemoPersistence: the last tic has not the commands of every player");
        }
        return commands;
    }
}
