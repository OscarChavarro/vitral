// Translation of java/base/src/test/vsdk/toolkit/media/music/MidiPortSynthesizerTest.java
import { describe, it } from "vitest";
import { expectEq, expectNear } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import type { MidiOutputPort } from "vsdk/toolkit/media/music/MidiOutputPort.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiEventController } from "vsdk/toolkit/media/music/MidiEventController.js";
import { MidiPortSynthesizer } from "vsdk/toolkit/media/music/MidiPortSynthesizer.js";

/**
Keeps the messages that it receives, as numbers, and their times
*/
class ListeningPort implements MidiOutputPort {
    public readonly messages = new ArrayList<string>();
    public readonly times = new ArrayList<number>();
    public time = 10.0;

    public getName(): string {
        return "test";
    }

    public isConnected(): boolean {
        return true;
    }

    public getTime(): number {
        return this.time;
    }

    public send(message: Uint8Array, inTime: number): void {
        this.messages.add(message.join(" "));
        this.times.add(inTime);
    }

    public forget(): void {
        this.messages.clear();
        this.times.clear();
    }
}

describe("MidiPortSynthesizerTest", () => {
    const note = (velocity: number): MidiEvent => {
        return MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 2, 60, velocity);
    };

    it("SendsTheLastValuesOfAChannelBeforeItsFirstNote", () => {
        // Arrange
        const port = new ListeningPort();
        const synthesizer = new MidiPortSynthesizer(port);

        // Action
        synthesizer.reset(1000);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 2, 10, 0));
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 2, 30, 0));
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 90));
        const before = port.messages.size();
        synthesizer.processEvent(note(100));

        // Assert: all the controllers reset, the pan, the volume, the program, the bend and the note
        expectEq(0, before);
        expectEq(6, port.messages.size());
        expectEq("178 121 0", port.messages.get(0));
        expectEq("178 10 64", port.messages.get(1));
        expectEq("178 7 90", port.messages.get(2));
        expectEq("194 30", port.messages.get(3));
        expectEq("226 0 64", port.messages.get(4));
        expectEq("146 60 100", port.messages.get(5));
    });

    it("EachMessageHasTheTimeOfItsFrame", () => {
        // Arrange
        const port = new ListeningPort();
        const synthesizer = new MidiPortSynthesizer(port);
        const samples: Int16Array = new Int16Array(2000);
        samples[500] = 7;

        // Action
        synthesizer.reset(1000);
        synthesizer.processEvent(note(100));
        synthesizer.render(samples, 0, 250);
        synthesizer.render(samples, 250, 250);
        port.forget();
        synthesizer.processEvent(note(0));
        port.time = 20.0;
        synthesizer.processEvent(note(50));
        synthesizer.render(samples, 500, 100);
        synthesizer.processEvent(note(0));

        // Assert: the frames that come late move the next ones
        expectEq(0, samples[500]!);
        expectNear(10.5, port.times.get(0), 1.0e-9);
        expectNear(20.0, port.times.get(1), 1.0e-9);
        expectNear(20.1, port.times.get(2), 1.0e-9);
    });

    it("SilencesTheChannelsUsedAndMutesWithTheVolume", () => {
        // Arrange
        const port = new ListeningPort();
        const synthesizer = new MidiPortSynthesizer(port);
        synthesizer.reset(1000);
        synthesizer.processEvent(note(100));
        port.forget();

        // Action
        synthesizer.setChannelAudible(2, false);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 80));
        synthesizer.setChannelAudible(2, true);
        synthesizer.reset(1000);
        synthesizer.reset(1000);

        // Assert: a second reset has nothing to silence
        expectEq(5, port.messages.size());
        expectEq("178 7 0", port.messages.get(0));
        expectEq("178 7 0", port.messages.get(1));
        expectEq("178 7 80", port.messages.get(2));
        expectEq("178 123 0", port.messages.get(3));
        expectEq("178 120 0", port.messages.get(4));
    });
});
