// The tests of java/base/src/test/vsdk/toolkit/media/music/synthesis/SampledSynthesizerTest.java that play nothing
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { GeneralMidi } from "vsdk/toolkit/media/music/GeneralMidi.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiSequence } from "vsdk/toolkit/media/music/MidiSequence.js";
import { MidiTrack } from "vsdk/toolkit/media/music/MidiTrack.js";
import { SampledInstrument } from "vsdk/toolkit/media/music/synthesis/SampledInstrument.js";
import { SampledInstrumentMap } from "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.js";
import { SampledRegion } from "vsdk/toolkit/media/music/synthesis/SampledRegion.js";

/**
The tests of SampledInstrument, SampledRegion and SampledInstrumentMap, with their helpers.
*/
describe("SampledInstrumentTest", () => {
    // The frames of a wave of the sound of the tests
    const WAVE = 100;

    // Some waves of a sine, at the pitch of the A of 440 Hz
    const sine = (waves: number): SampledRegion => {
        const samples = new Int16Array(waves * WAVE);
        for (let i = 0; i < samples.length; i++) {
            samples[i] = 20000.0 * Math.sin((2.0 * Math.PI * i) / WAVE);
        }
        return new SampledRegion(samples, 440 * WAVE, 69.0);
    };

    const mapOfAll = (): SampledInstrumentMap => {
        const map = new SampledInstrumentMap();
        for (let i = 0; i < GeneralMidi.PROGRAMS; i++) {
            map.setProgramFile(i, i === 5 ? "other" : "sine");
        }
        map.setPercussionFile(40, "drum");
        return map;
    };

    it("LoopsBothWays", () => {
        // Arrange
        const region = sine(2);

        // Action
        region.setLoop(0.25 * WAVE, 0.75 * WAVE, true);

        // Assert
        expectDoubleEq(WAVE, region.getLoopLength());
        expectEq(region.getSamples()[74], region.getPlayedSample(75));
        expectEq(region.getSamples()[25], region.getPlayedSample(124));
        expectEq(region.getSamples()[25], region.getPlayedSample(125));
    });

    it("ChoosesTheRegionOfAKey", () => {
        // Arrange
        const regions = new ArrayList<SampledRegion>();
        const low = sine(1);
        low.setPitches(0.0, 60.0);
        const high = sine(2);
        high.setPitches(80.0, 90.0);
        regions.add(high);
        regions.add(low);
        const instrument = new SampledInstrument("two", regions);

        // Action and assert: the key 70 is of none, and both have the same pitch
        expectEq(WAVE, instrument.getRegionOfKey(60).getSamples().length);
        expectEq(2 * WAVE, instrument.getRegionOfKey(80).getSamples().length);
        expectEq(2 * WAVE, instrument.getRegionOfKey(70).getSamples().length);
    });

    it("NamesTheFilesOfAMusic", () => {
        // Arrange
        const map = mapOfAll();
        const track = new MidiTrack();
        track.addEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 1, 5, 0));
        track.addEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 1, 60, 100));
        track.addEvent(MidiEvent.ofChannel(1, MidiEventCommand.NOTE_ON, 1, 61, 100));
        track.addEvent(MidiEvent.ofChannel(2, MidiEventCommand.NOTE_ON, 9, 40, 100));
        track.addEvent(MidiEvent.ofChannel(2, MidiEventCommand.NOTE_ON, 9, 41, 100));
        const tracks = new ArrayList<MidiTrack>();
        tracks.add(track);

        // Action
        const files = map.getFilesOf(new MidiSequence(0, 70, tracks));

        // Assert
        expectEq(2, files.size());
        expectEq("other", files.get(0));
        expectEq("drum", files.get(1));
        expectEq(3, map.getFiles().size());
    });
});
