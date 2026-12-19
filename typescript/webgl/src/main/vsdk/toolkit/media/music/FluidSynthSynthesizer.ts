import { MidiEventCommand } from "@vitral/base/vsdk/toolkit/media/music/MidiEventCommand";
import type { MidiEvent } from "@vitral/base/vsdk/toolkit/media/music/MidiEvent";
import type { MidiSynthesizer } from "@vitral/base/vsdk/toolkit/media/music/MidiSynthesizer";
import type { WaveTableBank, WaveTableInstrument, WaveTableRegion } from "./WaveTableMessages.js";

/**
The functions of the WebAssembly module of FluidSynth. A host builds it from the C library with a way in that takes
recorded sounds instead of SoundFonts, since FluidSynth does not read other ones.
*/
export interface FluidSynthModule {
    readonly HEAP16: Int16Array;
    readonly HEAPF64: Float64Array;
    _malloc(size: number): number;
    _free(address: number): void;
    /** @return 0 when it can not be opened */
    _openWaveTable(sampleRate: number, gain: number): number;
    /** @return the index of the instrument */
    _addInstrument(regionCount: number): number;
    _getRegionNumberCount(): number;
    _addRegion(instrument: number, numbers: number, samples: number, frames: number): void;
    _setProgram(program: number, instrument: number): void;
    _setPercussion(key: number, instrument: number): void;
    _setAudible(channel: number, audible: number): void;
    _reset(): void;
    _pressKey(channel: number, key: number, velocity: number): void;
    _releaseKey(channel: number, key: number): void;
    _changeController(channel: number, controller: number, value: number): void;
    _changeProgram(channel: number, program: number): void;
    _bendPitch(channel: number, bend: number): void;
    _renderFrames(samples: number, frames: number): void;
}

/**
The `MidiSynthesizer` of recorded sounds of the web: FluidSynth, compiled to WebAssembly, with the instruments of a
`WaveTableBank`. FluidSynth has the channels, the voices and their mix, and gives each sound its pitch; its module moves
the envelope, the tremolo and the vibrato of each region as the `SampledSynthesizer` of the other ports does.

A module has one synthesizer.
*/
export class FluidSynthSynthesizer implements MidiSynthesizer {
    /** With it a music is as loud as with the `SampledSynthesizer` of the other ports */
    private static readonly GAIN = 0.4;
    private static readonly STEREO = 2;
    private static readonly NUMBER_SIZE = 8;
    private static readonly SAMPLE_SIZE = 2;

    private buffer = 0;
    private bufferFrames = 0;

    public constructor(
        private readonly module: FluidSynthModule,
        bank: WaveTableBank,
        sampleRate: number,
    ) {
        if (module._openWaveTable(sampleRate, FluidSynthSynthesizer.GAIN) === 0) {
            throw new Error("FluidSynth could not be opened");
        }
        bank.instruments.forEach((regions) => this.addRegions(regions));
        bank.programs.forEach((instrument, program) => module._setProgram(program, instrument));
        bank.percussions.forEach((instrument, key) => module._setPercussion(key, instrument));
    }

    /** Adds an instrument for some programs and some keys of the percussion, also while it plays. */
    public addInstrument(added: WaveTableInstrument): void {
        const instrument = this.addRegions(added.regions);
        added.programs.forEach((program) => this.module._setProgram(program, instrument));
        added.percussions.forEach((key) => this.module._setPercussion(key, instrument));
    }

    private addRegions(regions: readonly WaveTableRegion[]): number {
        const instrument = this.module._addInstrument(regions.length);
        regions.forEach((region) => this.addRegion(instrument, region));
        return instrument;
    }

    private addRegion(instrument: number, region: WaveTableRegion): void {
        const { module } = this;
        if (region.numbers.length !== module._getRegionNumberCount()) {
            throw new Error("The module of FluidSynth has other fields in its regions");
        }
        const numbers = module._malloc(FluidSynthSynthesizer.NUMBER_SIZE * region.numbers.length);
        const samples = module._malloc(FluidSynthSynthesizer.SAMPLE_SIZE * Math.max(1, region.samples.length));
        module.HEAPF64.set(region.numbers, numbers / FluidSynthSynthesizer.NUMBER_SIZE);
        module.HEAP16.set(region.samples, samples / FluidSynthSynthesizer.SAMPLE_SIZE);
        module._addRegion(instrument, numbers, samples, region.samples.length);
        module._free(samples);
        module._free(numbers);
    }

    /** The sample rate is the one of the constructor. */
    public reset(_sampleRate: number): void {
        this.module._reset();
    }

    public setChannelAudible(channel: number, audible: boolean): void {
        this.module._setAudible(channel, audible ? 1 : 0);
    }

    public processEvent(event: MidiEvent): void {
        const channel = event.getChannel();
        if (event.isKeyPress()) {
            this.module._pressKey(channel, event.getData(0), event.getData(1));
            return;
        }
        if (event.isKeyRelease()) {
            this.module._releaseKey(channel, event.getData(0));
            return;
        }
        switch (event.getCommand()) {
            case MidiEventCommand.PROGRAM_CHANGE:
                this.module._changeProgram(channel, event.getData(0));
                break;
            case MidiEventCommand.CONTROL_CHANGE:
                this.module._changeController(channel, event.getData(0), event.getData(1));
                break;
            case MidiEventCommand.PITCH_BEND:
                this.module._bendPitch(channel, event.getBend());
                break;
            default:
                break;
        }
    }

    public render(samples: Int16Array, firstFrame: number, frames: number): void {
        if (frames > this.bufferFrames) {
            this.module._free(this.buffer);
            this.buffer = this.module._malloc(
                FluidSynthSynthesizer.SAMPLE_SIZE * FluidSynthSynthesizer.STEREO * frames,
            );
            this.bufferFrames = frames;
        }
        this.module._renderFrames(this.buffer, frames);
        const start = this.buffer / FluidSynthSynthesizer.SAMPLE_SIZE;
        samples.set(
            this.module.HEAP16.subarray(start, start + FluidSynthSynthesizer.STEREO * frames),
            FluidSynthSynthesizer.STEREO * firstFrame,
        );
    }
}
