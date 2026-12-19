import type { SampledInstrument, SampledInstrumentBank, SampledOscillation, SampledRegion } from "@vitral/base";
import { GeneralMidi, SampledEnvelope } from "@vitral/base";
import type { MidiWorkerSound } from "./MidiWorkerEngine.js";
import type { MidiLiveWorkletOrder, MidiWorkletOrder } from "./MidiWorkletMessages.js";
import { WholeLoopSound } from "./WholeLoopSound.js";

/** A `SampledRegion` as plain data. */
export interface WaveTableRegion {
    /** In the order of the fields of `RegionData`, the structure of the module of FluidSynth */
    readonly numbers: Float64Array;
    readonly samples: Int16Array;
}

/** The instruments of a music as plain data. A program or a key has the index of its instrument, or -1 */
export interface WaveTableBank {
    readonly kind: "instruments";
    readonly instruments: readonly (readonly WaveTableRegion[])[];
    readonly programs: readonly number[];
    readonly percussions: readonly number[];
}

/** What the worker plays, and where it sends the samples. */
export interface WaveTableMusic extends MidiWorkerSound {
    /** The sequence as a standard MIDI file */
    readonly sequence: Uint8Array;
    /** The address of the script of the module of FluidSynth */
    readonly module: string;
}

/** One more instrument as plain data, for a worker that plays the notes of the moment. */
export interface WaveTableInstrument {
    readonly kind: "instrument";
    readonly regions: readonly WaveTableRegion[];
    readonly programs: readonly number[];
    readonly percussions: readonly number[];
}

/** What the worker needs to play the notes of the moment instead of a music. */
export interface WaveTableLive extends MidiWorkerSound {
    readonly kind: "live";
    /** The address of the script of the module of FluidSynth */
    readonly module: string;
}

/** After `WaveTableLive`, the notes and the instruments. */
export type WaveTableLiveOrder = MidiLiveWorkletOrder | WaveTableInstrument;

/** After the music, the orders and, when they are there, the instruments. */
export type WaveTableOrder = MidiWorkletOrder | WaveTableBank;

/** The instruments of a `SampledInstrumentBank` as plain data for the module of FluidSynth. */
export class WaveTableBanks {
    private constructor() {}

    public static toMessage(bank: SampledInstrumentBank): WaveTableBank {
        const indexes = new Map<SampledInstrument, number>();
        const instruments: WaveTableRegion[][] = [];
        for (let i = 0; i < bank.getInstrumentCount(); i++) {
            const instrument = bank.getInstrument(i);
            indexes.set(instrument, i);
            instruments.push(WaveTableBanks.toRegions(instrument));
        }
        const indexOf = (instrument: SampledInstrument | null): number =>
            instrument === null ? -1 : indexes.get(instrument)!;
        return {
            kind: "instruments",
            instruments,
            programs: Array.from({ length: GeneralMidi.PROGRAMS }, (_, i) => indexOf(bank.getProgram(i))),
            percussions: Array.from({ length: GeneralMidi.KEYS }, (_, i) => indexOf(bank.getPercussion(i))),
        };
    }

    public static toInstrument(
        instrument: SampledInstrument,
        programs: readonly number[],
        percussions: readonly number[],
    ): WaveTableInstrument {
        return { kind: "instrument", regions: WaveTableBanks.toRegions(instrument), programs, percussions };
    }

    private static toRegions(instrument: SampledInstrument): WaveTableRegion[] {
        const regions: WaveTableRegion[] = [];
        for (let i = 0; i < instrument.getRegionCount(); i++) {
            regions.push(WaveTableBanks.toRegion(instrument.getRegion(i)));
        }
        return regions;
    }

    private static toRegion(region: SampledRegion): WaveTableRegion {
        const sound = new WholeLoopSound(region);
        const envelope = region.getEnvelope();
        const levels = Array.from({ length: SampledEnvelope.LEVELS }, (_, i) => envelope.getLevel(i));
        const speeds = Array.from({ length: SampledEnvelope.LEVELS }, (_, i) => envelope.getSpeed(i));
        const numbers = Float64Array.of(
            region.getSampleRate(),
            region.getRootPitch(),
            region.getLowPitch(),
            region.getHighPitch(),
            region.getScaleKey(),
            region.getScale(),
            region.getBalance(),
            sound.getLoopStart(),
            sound.getLoopEnd(),
            envelope.isHeld() ? 1 : 0,
            ...levels,
            ...speeds,
            ...WaveTableBanks.numbersOf(region.getTremolo()),
            ...WaveTableBanks.numbersOf(region.getVibrato()),
        );
        return { numbers, samples: sound.getSamples() };
    }

    private static numbersOf(oscillation: SampledOscillation): number[] {
        return [oscillation.getFrequency(), oscillation.getDepth(), oscillation.getSweep()];
    }
}
