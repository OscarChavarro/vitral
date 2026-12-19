// Translation of java/base/src/test/vsdk/toolkit/media/music/MidiLiveSynthesizerTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectNear, expectTrue } from "../../GTestAssertions.js";
import { FakeSoundDevice } from "./FakeSoundDevice.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiLiveSynthesizer } from "vsdk/toolkit/media/music/MidiLiveSynthesizer.js";
import type { MidiSynthesizer } from "vsdk/toolkit/media/music/MidiSynthesizer.js";

/**
Gives the number of each frame while a key is pressed, and silence after it
*/
class CountingSynthesizer implements MidiSynthesizer {
    public frame = 0;
    public pressed = false;

    public reset(): void {
        this.frame = 0;
        this.pressed = false;
    }

    public processEvent(event: MidiEvent): void {
        this.pressed = event.isKeyPress();
    }

    public setChannelAudible(): void {}

    public render(samples: Int16Array, firstFrame: number, frames: number): void {
        for (let i = 0; i < frames; i++) {
            this.frame++;
            samples[2 * (firstFrame + i)] = this.pressed ? this.frame : 0;
            samples[2 * (firstFrame + i) + 1] = this.pressed ? this.frame : 0;
        }
    }
}

describe("MidiLiveSynthesizerTest", () => {
    it("playsTheMessagesAndKeepsTheLastSamples", () => {
        // Arrange
        const synthesizer = new CountingSynthesizer();
        const device = new FakeSoundDevice(true);
        const engine = new MidiLiveSynthesizer(synthesizer, device);
        const wave = new Array<number>(4).fill(0);

        // Action
        const openBefore = device.isOpen();
        engine.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 60, 100));
        device.play(30);
        engine.readWave(wave);

        // Assert: the wave goes around its samples, and ends in the last frame given
        expectFalse(openBefore);
        expectTrue(device.isOpen());
        expectEq(30 * 441, synthesizer.frame);
        for (let i = 0; i < wave.length; i++) {
            expectNear((30 * 441 - 3 + i) / 32768.0, wave[i], 1.0e-9);
        }
        engine.stop();
        engine.readWave(wave);
        expectFalse(device.isOpen());
        expectNear(0.0, wave[3], 1.0e-9);
    });

    it("isSilentWithoutADevice", () => {
        // Arrange
        const engine = new MidiLiveSynthesizer(new CountingSynthesizer(), new FakeSoundDevice(false));
        const wave = new Array<number>(2 * MidiLiveSynthesizer.WAVE_FRAMES).fill(0);

        // Action
        engine.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 60, 100));
        engine.readWave(wave);

        // Assert
        expectNear(0.0, wave[0], 1.0e-9);
        expectNear(0.0, wave[wave.length - 1], 1.0e-9);
    });
});
