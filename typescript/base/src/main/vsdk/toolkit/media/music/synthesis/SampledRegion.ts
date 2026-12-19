import { GeneralMidi } from "../GeneralMidi.js";
import { SampledEnvelope } from "./SampledEnvelope.js";
import { SampledOscillation } from "./SampledOscillation.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.SampledRegion`.

A recorded sound of a `SampledInstrument` and the keys that play it: its samples (mono, signed, of 16 bits), the pitch
that they have at their sample rate, and how they are played. The pitches are in semitones from the key 0.

The end of a sound with a loop is played again and again while the note is heard, from a frame to another one, which
may be between two samples: so a loop of some waves is in tune. A loop of both ways is played forward and backward in
turns; it is the same as a longer loop of one way, the one of `getLoopLength` and `getPlayedSample`.
*/
export class SampledRegion {
    private readonly samples: Int16Array;
    private readonly sampleRate: number;
    private readonly rootPitch: number;
    private lowPitch: number;
    private highPitch: number;
    private loopStart: number;
    private loopEnd: number;
    private loopedBothWays: boolean;
    private scaleKey: number;
    private scale: number;
    private balance: number;
    private envelope: SampledEnvelope;
    private tremolo: SampledOscillation;
    private vibrato: SampledOscillation;

    /**
    The sound of a pitch, for every key, without a loop, a tremolo nor a vibrato, at both sides and with the flat
    envelope
    */
    public constructor(inSamples: Int16Array, inSampleRate: number, inRootPitch: number) {
        this.samples = inSamples;
        this.sampleRate = inSampleRate;
        this.rootPitch = inRootPitch;
        this.lowPitch = 0.0;
        this.highPitch = GeneralMidi.KEYS;
        this.loopStart = 0.0;
        this.loopEnd = 0.0;
        this.loopedBothWays = false;
        this.scaleKey = 0;
        this.scale = 1.0;
        this.balance = 0.0;
        this.envelope = SampledEnvelope.flat();
        this.tremolo = SampledOscillation.still();
        this.vibrato = SampledOscillation.still();
    }

    public getSamples(): Int16Array {
        return this.samples;
    }

    public getSampleRate(): number {
        return this.sampleRate;
    }

    public getRootPitch(): number {
        return this.rootPitch;
    }

    public getLowPitch(): number {
        return this.lowPitch;
    }

    public getHighPitch(): number {
        return this.highPitch;
    }

    /**
    The pitches of the keys that play it
    */
    public setPitches(low: number, high: number): void {
        this.lowPitch = low;
        this.highPitch = high;
    }

    public hasLoop(): boolean {
        return this.loopEnd > this.loopStart;
    }

    public getLoopStart(): number {
        return this.loopStart;
    }

    public getLoopEnd(): number {
        return this.loopEnd;
    }

    public isLoopedBothWays(): boolean {
        return this.loopedBothWays;
    }

    /**
    @param start the first frame of the loop, and the parts of one
    @param end the frame after the last one of the loop; the loop of both ways turns there
    */
    public setLoop(start: number, end: number, bothWays: boolean): void {
        this.loopStart = start;
        this.loopEnd = Math.min(end, this.samples.length);
        this.loopedBothWays = bothWays;
    }

    /**
    The frames that are played before the loop starts again, 0 without a loop
    */
    public getLoopLength(): number {
        if (!this.hasLoop()) {
            return 0.0;
        }
        return this.loopedBothWays ? 2.0 * (this.loopEnd - this.loopStart) : this.loopEnd - this.loopStart;
    }

    /**
    The frame of the samples that is heard at a frame since the start of the note, as if the loops were not there
    */
    public getPlayedFrame(frame: number): number {
        if (!this.hasLoop()) {
            return frame;
        }
        let place = frame;
        const start = Math.round(this.loopStart);
        const length = Math.max(1, Math.round(this.getLoopLength()));
        if (place >= start + length) {
            place = start + ((place - start) % length);
        }
        if (this.loopedBothWays && place >= start + Math.trunc(length / 2)) {
            place = 2 * start + length - 1 - place;
        }
        return place;
    }

    /**
    The sample of a frame of `getPlayedFrame`: silence after the end of a sound without a loop
    */
    public getPlayedSample(frame: number): number {
        const place = this.getPlayedFrame(frame);
        return place < 0 || place >= this.samples.length ? 0 : this.samples[place]!;
    }

    /**
    The key that sounds with its own pitch, whatever the scale is
    */
    public getScaleKey(): number {
        return this.scaleKey;
    }

    /**
    The semitones from a key to the next one: 1 in a musical instrument, and 0 in a percussion that has always the same
    pitch
    */
    public getScale(): number {
        return this.scale;
    }

    public setScale(key: number, semitones: number): void {
        this.scaleKey = key;
        this.scale = semitones;
    }

    /**
    The pitch that a key gives to it
    */
    public pitchOf(key: number): number {
        return this.scaleKey + (key - this.scaleKey) * this.scale;
    }

    /**
    Where it is heard, from -1 (left) to 1 (right), around the place of its channel
    */
    public getBalance(): number {
        return this.balance;
    }

    public setBalance(value: number): void {
        this.balance = value;
    }

    public getEnvelope(): SampledEnvelope {
        return this.envelope;
    }

    public setEnvelope(value: SampledEnvelope): void {
        this.envelope = value;
    }

    public getTremolo(): SampledOscillation {
        return this.tremolo;
    }

    public setTremolo(value: SampledOscillation): void {
        this.tremolo = value;
    }

    public getVibrato(): SampledOscillation {
        return this.vibrato;
    }

    public setVibrato(value: SampledOscillation): void {
        this.vibrato = value;
    }
}
