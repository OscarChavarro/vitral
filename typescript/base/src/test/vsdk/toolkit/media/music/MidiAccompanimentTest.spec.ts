// Translation of java/base/src/test/vsdk/toolkit/media/music/MidiAccompanimentTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { MidiAccompaniment } from "vsdk/toolkit/media/music/MidiAccompaniment.js";
import type { MidiEngine } from "vsdk/toolkit/media/music/MidiEngine.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiPlayer } from "vsdk/toolkit/media/music/MidiPlayer.js";
import { MidiSequence } from "vsdk/toolkit/media/music/MidiSequence.js";
import { MidiTrack } from "vsdk/toolkit/media/music/MidiTrack.js";

/**
Keeps where it was asked to play from, and is where the test says
*/
class AskedEngine implements MidiEngine {
    public readonly starts = new ArrayList<number>();
    public working = true;
    public playing = false;
    public position = 0.0;

    public play(second: number): boolean {
        this.starts.add(second);
        this.position = second;
        this.playing = this.working;
        return this.working;
    }

    public stop(): void {
        this.playing = false;
    }

    public isPlaying(): boolean {
        return this.playing;
    }

    public getPosition(): number {
        return this.position;
    }

    public setVolume(): void {}

    public setPan(): void {}

    public setAudible(): void {}
}

describe("MidiAccompanimentTest", () => {
    /**
    A music of 2 seconds
    */
    const accompanimentOf = (engine: AskedEngine): MidiAccompaniment => {
        const track = new MidiTrack();
        track.addEvent(MidiEvent.ofChannel(200, MidiEventCommand.NOTE_OFF, 0, 60, 0));
        const tracks = new ArrayList<MidiTrack>();
        tracks.add(track);
        return new MidiAccompaniment(
            new MidiPlayer(new MidiSequence(MidiSequence.ONE_TRACK, 50, tracks), {
                getName: () => "asked",
                createEngine: () => engine,
            }),
        );
    };

    it("StartsAndGoesOnWhereTheOtherOneIs", () => {
        // Arrange
        const engine = new AskedEngine();
        const accompaniment = accompanimentOf(engine);

        // Action and assert
        accompaniment.follow(0.0);
        accompaniment.follow(0.5);
        expectEq(1, engine.starts.size());
        expectTrue(engine.playing);
        accompaniment.pause();
        expectFalse(engine.playing);
        accompaniment.follow(5.5);
        expectEq(2, engine.starts.size());
        expectEq(1.5, engine.starts.get(1));
        accompaniment.dispose();
        expectFalse(engine.playing);
    });

    it("StartsAgainWhenItEnds", () => {
        // Arrange
        const engine = new AskedEngine();
        const accompaniment = accompanimentOf(engine);

        // Action
        accompaniment.follow(1.0);
        engine.position = 2.01;
        accompaniment.follow(2.0);

        // Assert
        expectEq(2, engine.starts.size());
        expectEq(0.0, engine.starts.get(1));
    });

    it("DoesNotAskAgainInEachFrameWhenNothingPlaysIt", () => {
        // Arrange
        const engine = new AskedEngine();
        engine.working = false;
        const accompaniment = accompanimentOf(engine);

        // Action
        accompaniment.follow(0.0);
        accompaniment.follow(0.1);

        // Assert
        expectEq(1, engine.starts.size());
    });
});
