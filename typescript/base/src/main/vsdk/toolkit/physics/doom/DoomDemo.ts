import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DoomTicCommand } from "./DoomTicCommand.js";

/**
Port of `vsdk.toolkit.physics.doom.DoomDemo`.

A demo of the Doom engine (the DEMO* lumps, the .lmp files): the version of
the engine that recorded it, the game that it starts (the skill, the episode,
the map and the options), the players in the game, and the commands of each
tic, one for each player in the game in the order of the players.
*/
export class DoomDemo {
    public static readonly MAXIMUM_PLAYERS = 4;
    /// The version of the demos recorded before Doom 1.4, which keep neither their version nor the options
    public static readonly NO_VERSION = -1;
    /// The version of the demos with turns of 16 bits ("Doom 1.91", the -longtics of Chocolate Doom)
    public static readonly LONG_TICS_VERSION = 111;

    private readonly version: number;
    private readonly skill: number;
    private readonly episode: number;
    private readonly map: number;
    private readonly deathmatch: number;
    private readonly respawn: boolean;
    private readonly fast: boolean;
    private readonly noMonsters: boolean;
    private readonly consolePlayer: number;
    private readonly playing: boolean[];
    private readonly commands: ArrayList<DoomTicCommand>;

    /**
    The options are 0 when the version is NO_VERSION. playing has
    MAXIMUM_PLAYERS elements; commands has the commands of each tic, one for
    each player that plays
    */
    /// BORROW: `inPlayingRef`: valid during the call
    public constructor(
        inVersion: number,
        inSkill: number,
        inEpisode: number,
        inMap: number,
        inDeathmatch: number,
        inRespawn: boolean,
        inFast: boolean,
        inNoMonsters: boolean,
        inConsolePlayer: number,
        inPlayingRef: readonly boolean[],
        inCommands: ArrayList<DoomTicCommand>,
    ) {
        this.version = inVersion;
        this.skill = inSkill;
        this.episode = inEpisode;
        this.map = inMap;
        this.deathmatch = inDeathmatch;
        this.respawn = inRespawn;
        this.fast = inFast;
        this.noMonsters = inNoMonsters;
        this.consolePlayer = inConsolePlayer;
        this.playing = inPlayingRef.slice();
        this.commands = new ArrayList<DoomTicCommand>(inCommands);
    }

    /**
    The version that recorded the demo: 109 for Doom 1.9, LONG_TICS_VERSION
    or NO_VERSION
    */
    public getVersion(): number {
        return this.version;
    }

    /**
    From 0 (I'm too young to die) to 4 (Nightmare!)
    */
    public getSkill(): number {
        return this.skill;
    }

    /**
    The episode, from 1, or 1 in Doom II
    */
    public getEpisode(): number {
        return this.episode;
    }

    public getMap(): number {
        return this.map;
    }

    /**
    The name of the map of the demo: ExMy in the games of episodes (Doom,
    The Ultimate Doom), MAPxx in the others (Doom II, Final Doom)
    */
    public getMapName(withEpisodes: boolean): string {
        return withEpisodes
            ? "E" + String(this.episode) + "M" + String(this.map)
            : "MAP" + String(this.map).padStart(2, "0");
    }

    /**
    0 for a cooperative game, 1 for deathmatch, 2 for altdeath
    */
    public getDeathmatch(): number {
        return this.deathmatch;
    }

    public isRespawn(): boolean {
        return this.respawn;
    }

    public isFast(): boolean {
        return this.fast;
    }

    public isNoMonsters(): boolean {
        return this.noMonsters;
    }

    /**
    The player whose view the demo shows
    */
    public getConsolePlayer(): number {
        return this.consolePlayer;
    }

    public isPlaying(player: number): boolean {
        return this.playing[player]!;
    }

    public getPlayerCount(): number {
        let count = 0;
        for (let i = 0; i < DoomDemo.MAXIMUM_PLAYERS; i++) {
            count += this.playing[i] ? 1 : 0;
        }
        return count;
    }

    /**
    The position of a player among the ones that play, the index of its
    commands in a tic (0 for a player that does not play)
    */
    public getPlayerIndex(player: number): number {
        let index = 0;
        for (let i = 0; i < player; i++) {
            index += this.playing[i] ? 1 : 0;
        }
        return this.playing[player] ? index : 0;
    }

    public getTicCount(): number {
        return Math.trunc(this.commands.size() / this.getPlayerCount());
    }

    /**
    The command of a tic for the player number playerIndex among the ones
    that play (getPlayerIndex)
    */
    public getCommand(tic: number, playerIndex: number): DoomTicCommand {
        return this.commands.get(tic * this.getPlayerCount() + playerIndex);
    }
}
