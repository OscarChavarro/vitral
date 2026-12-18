// Translation of java/base/src/test/vsdk/toolkit/media/doom/DoomMapSongTest.java
import { describe, it } from "vitest";
import { expectEq, expectTrue } from "../../GTestAssertions.js";
import { DoomMapSong } from "vsdk/toolkit/media/doom/DoomMapSong.js";

describe("DoomMapSongTest", () => {
    it("GivesTheSongOfEachMapOfTheGames", () => {
        expectEq("D_E1M5", DoomMapSong.lumpOf("E1M5"));
        expectEq("D_E3M9", DoomMapSong.lumpOf("e3m9"));
        expectEq("D_E3M4", DoomMapSong.lumpOf("E4M1"));
        expectEq("D_E3M2", DoomMapSong.lumpOf("E4M2"));
        expectEq("D_E1M9", DoomMapSong.lumpOf("E4M9"));
        expectEq("D_RUNNIN", DoomMapSong.lumpOf("MAP01"));
        expectEq("D_ULTIMA", DoomMapSong.lumpOf("MAP32"));
    });

    it("GivesNothingForTheOtherNames", () => {
        expectTrue(DoomMapSong.lumpOf("E5M1") === null);
        expectTrue(DoomMapSong.lumpOf("E1M0") === null);
        expectTrue(DoomMapSong.lumpOf("MAP00") === null);
        expectTrue(DoomMapSong.lumpOf("MAP33") === null);
        expectTrue(DoomMapSong.lumpOf("THINGS") === null);
    });
});
