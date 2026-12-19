// Translation of java/base/src/test/vsdk/toolkit/media/music/MidiPlayerTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectNear, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiEventController } from "vsdk/toolkit/media/music/MidiEventController.js";
import { MidiDeviceOutput } from "vsdk/toolkit/media/music/MidiDeviceOutput.js";
import { MidiPlayer } from "vsdk/toolkit/media/music/MidiPlayer.js";
import { MidiPlayerState } from "vsdk/toolkit/media/music/MidiPlayerState.js";
import { MidiSequence } from "vsdk/toolkit/media/music/MidiSequence.js";
import { MidiSequencer } from "vsdk/toolkit/media/music/MidiSequencer.js";
import { MidiTrack } from "vsdk/toolkit/media/music/MidiTrack.js";
import { GeneralMidi } from "vsdk/toolkit/media/music/GeneralMidi.js";
import type { MidiSynthesizer } from "vsdk/toolkit/media/music/MidiSynthesizer.js";
import { FakeSoundDevice } from "./FakeSoundDevice.js";

/**
Keeps the events that it receives and gives the frames of each one
*/
class ListeningSynthesizer implements MidiSynthesizer {
    public readonly heard = new ArrayList<string>();
    public readonly audible = new Array<boolean>(GeneralMidi.CHANNELS).fill(false);
    private framesSinceReset = 0;

    public reset(): void {
        this.heard.clear();
        this.framesSinceReset = 0;
    }

    public processEvent(event: MidiEvent): void {
        this.heard.add(this.framesSinceReset + " " + event.describe());
    }

    public setChannelAudible(channel: number, inAudible: boolean): void {
        this.audible[channel] = inAudible;
    }

    public render(samples: Int16Array, firstFrame: number, frames: number): void {
        this.framesSinceReset += frames;
    }
}

describe("MidiPlayerTest", () => {
    /**
    At 100 ticks in a second: a program and a volume at the start, a note in the second 1 and its end in the 3
    */
    const sequence = (): MidiSequence => {
        const track = new MidiTrack();
        track.addEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 0, 30, 0));
        track.addEvent(MidiEvent.ofController(0, 0, MidiEventController.VOLUME, 90));
        track.addEvent(MidiEvent.ofChannel(100, MidiEventCommand.NOTE_ON, 0, 60, 100));
        track.addEvent(MidiEvent.ofChannel(300, MidiEventCommand.NOTE_OFF, 0, 60, 0));
        const tracks = new ArrayList<MidiTrack>();
        tracks.add(track);
        return new MidiSequence(MidiSequence.ONE_TRACK, 50, tracks);
    };

    it("GivesEachEventAtItsFrame", () => {
        // Arrange
        const synthesizer = new ListeningSynthesizer();
        const device = new FakeSoundDevice(true);
        const player = new MidiPlayer(sequence(), new MidiDeviceOutput("test", synthesizer, device));

        // Action
        expectTrue(player.play());
        device.play(51);

        // Assert: the period of a fiftieth of a second does not move the note
        expectEq(3, synthesizer.heard.size());
        expectEq("0 channel 1: program 30 Distortion Guitar", synthesizer.heard.get(0));
        expectEq("0 channel 1: volume 90", synthesizer.heard.get(1));
        expectEq("44100 channel 1: note on C4, velocity 100", synthesizer.heard.get(2));
        expectTrue(player.getState() === MidiPlayerState.PLAYING);
        expectNear(0.99, player.getPosition(), 0.011);
        expectNear(3.0, player.getDuration(), 1.0e-9);
        player.dispose();
        expectFalse(device.isOpen());
    });

    it("GoesToAPositionWithTheValuesThatTheEventsBeforeItLeft", () => {
        // Arrange
        const synthesizer = new ListeningSynthesizer();
        const device = new FakeSoundDevice(true);
        const player = new MidiPlayer(sequence(), new MidiDeviceOutput("test", synthesizer, device));

        // Action
        player.seek(2.0);

        // Assert: the note that started before is not heard
        expectTrue(player.getState() === MidiPlayerState.PAUSED);
        expectTrue(player.play());
        expectEq(2, synthesizer.heard.size());
        device.play(51);
        expectEq(3, synthesizer.heard.size());
        expectEq("44100 channel 1: note off C4", synthesizer.heard.get(2));
        player.pause();
        expectTrue(player.getState() === MidiPlayerState.PAUSED);
        expectNear(2.99, player.getPosition(), 0.011);
        player.stop();
        expectNear(0.0, player.getPosition(), 1.0e-9);
    });

    it("KeepsTheVolumeOfTheUserOverTheOneOfTheSequence", () => {
        // Arrange
        const synthesizer = new ListeningSynthesizer();
        const device = new FakeSoundDevice(true);
        const player = new MidiPlayer(sequence(), new MidiDeviceOutput("test", synthesizer, device));

        // Action
        player.setVolume(0, 20);
        player.setAudible(3, false);
        player.play();
        device.play(1);

        // Assert
        expectEq(2, synthesizer.heard.size());
        expectEq("0 channel 1: volume 20", synthesizer.heard.get(0));
        expectFalse(synthesizer.audible[3]!);
        expectTrue(synthesizer.audible[0]!);
        player.setVolume(0, MidiPlayer.OF_THE_SEQUENCE);
        expectEq("882 channel 1: volume 90", synthesizer.heard.get(2));
    });

    it("StopsAfterTheLastNoteFades", () => {
        // Arrange
        const device = new FakeSoundDevice(true);
        const player = new MidiPlayer(sequence(), new MidiDeviceOutput("test", new ListeningSynthesizer(), device));
        const silent = new MidiPlayer(
            sequence(),
            new MidiDeviceOutput("silent", new ListeningSynthesizer(), new FakeSoundDevice(false)),
        );

        // Action and assert
        player.play();
        device.play(190);
        player.update();
        expectTrue(player.getState() === MidiPlayerState.PLAYING);
        device.play(13);
        player.update();
        expectTrue(player.getState() === MidiPlayerState.STOPPED);
        expectFalse(device.isOpen());
        expectFalse(silent.play());
        expectTrue(silent.getState() === MidiPlayerState.STOPPED);
    });

    it("GoesOnInAnotherOutput", () => {
        // Arrange
        const first = new ListeningSynthesizer();
        const second = new ListeningSynthesizer();
        const firstDevice = new FakeSoundDevice(true);
        const secondDevice = new FakeSoundDevice(true);
        const player = new MidiPlayer(sequence(), new MidiDeviceOutput("first", first, firstDevice));
        player.play();
        firstDevice.play(102);

        // Action
        player.setOutput(new MidiDeviceOutput("second", second, secondDevice));

        // Assert: the first one is silent, and the second one has the values of the channels and the next note
        expectTrue(player.getState() === MidiPlayerState.PLAYING);
        expectFalse(firstDevice.isOpen());
        expectTrue(secondDevice.isOpen());
        expectEq(0, first.heard.size());
        expectNear(2.0, player.getPosition(), 0.03);
        secondDevice.play(52);
        expectEq(3, second.heard.size());
        player.dispose();
    });

    it("TheSequencerStartsAgainAtItsLastEventWhenItLoops", () => {
        // Arrange
        const synthesizer = new ListeningSynthesizer();
        const device = new FakeSoundDevice(true);
        const sequencer = new MidiSequencer(sequence(), synthesizer, device);
        sequencer.setLooping(true);

        // Action: the last event is in the second 3
        expectTrue(sequencer.play(0.0));
        device.play(151);
        const end = sequencer.getPosition();
        const heardAtTheEnd = synthesizer.heard.size();
        device.play(51);

        // Assert: the channels have the values of General MIDI, and then the first events, in the same frame
        expectEq(4 + 6 * GeneralMidi.CHANNELS + 2, heardAtTheEnd);
        expectEq("132300 channel 1: note off C4", synthesizer.heard.get(3));
        expectEq("132300 channel 1: volume 90", synthesizer.heard.get(heardAtTheEnd - 1));
        expectEq(heardAtTheEnd + 1, synthesizer.heard.size());
        expectEq("176400 channel 1: note on C4, velocity 100", synthesizer.heard.get(heardAtTheEnd));
        expectNear(2.99, end, 0.011);
        expectNear(1.01, sequencer.getPosition(), 0.011);
        sequencer.stop();
    });
});
