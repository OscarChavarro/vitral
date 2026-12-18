// Port of java/base/src/test/vsdk/toolkit/media/sound/PcmSoundPlayerTest.java
import { describe, expect, it } from "vitest";
import { PcmSound } from "vsdk/toolkit/media/sound/PcmSound.js";
import { PcmSoundPlayer } from "vsdk/toolkit/media/sound/PcmSoundPlayer.js";
import { FakePcmSoundOutput } from "./FakePcmSoundOutput.js";

/**
The states and the positions of a `PcmSoundPlayer` over an output whose clock the test moves.
*/
const playerOf = (output: FakePcmSoundOutput): PcmSoundPlayer =>
    new PcmSoundPlayer(new PcmSound(10, 1, 8, new Uint8Array(20)), output);

describe("PcmSoundPlayerTest", () => {
    it("playsPausesAndGoesOnFromThere", () => {
        const output = new FakePcmSoundOutput(2.0);
        const player = playerOf(output);

        expect(player.getDuration()).toBe(2.0);
        expect(player.getState()).toBe(PcmSoundPlayer.STOPPED);
        expect(player.play()).toBe(true);
        output.advance(0.5);
        expect(player.getPosition()).toBe(0.5);
        player.pause();
        expect(output.isPlaying()).toBe(false);
        expect(player.getState()).toBe(PcmSoundPlayer.PAUSED);
        expect(player.getPosition()).toBe(0.5);
        player.play();
        output.advance(0.25);
        expect(player.getState()).toBe(PcmSoundPlayer.PLAYING);
        expect(player.getPosition()).toBe(0.75);
    });

    it("isStoppedAtItsStartAfterItsEnd", () => {
        const output = new FakePcmSoundOutput(2.0);
        const player = playerOf(output);

        player.play();
        output.advance(2.5);

        expect(player.getState()).toBe(PcmSoundPlayer.STOPPED);
        expect(player.getPosition()).toBe(0);
        expect(output.getStopCount()).toBe(1);
    });

    it("goesToAPositionInEachState", () => {
        const output = new FakePcmSoundOutput(2.0);
        const player = playerOf(output);

        player.seek(0.0);
        expect(player.getState()).toBe(PcmSoundPlayer.STOPPED);
        player.seek(1.0);
        expect(player.getState()).toBe(PcmSoundPlayer.PAUSED);
        player.play();
        player.seek(1.5);
        expect(player.getState()).toBe(PcmSoundPlayer.PLAYING);
        expect(player.getPosition()).toBe(1.5);
        player.pause();
        player.seek(9.0);
        expect(player.getPosition()).toBe(2.0);
        player.play();
        expect(player.getPosition()).toBe(0);
        player.stop();
        expect(player.getState()).toBe(PcmSoundPlayer.STOPPED);
    });

    it("doesNotPlayWithoutADeviceOrWithoutSamples", () => {
        const output = new FakePcmSoundOutput(2.0);
        output.setBroken(true);
        const player = playerOf(output);
        const empty = new PcmSoundPlayer(new PcmSound(10, 1, 8, new Uint8Array(0)), new FakePcmSoundOutput(0.0));

        expect(player.play()).toBe(false);
        expect(player.getState()).toBe(PcmSoundPlayer.STOPPED);
        expect(empty.play()).toBe(false);
        player.dispose();
        expect(output.isDisposed()).toBe(true);
    });
});
