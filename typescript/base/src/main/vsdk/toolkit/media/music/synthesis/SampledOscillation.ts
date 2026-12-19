/**
Port of `vsdk.toolkit.media.music.synthesis.SampledOscillation`.

A slow sine that moves the loudness (tremolo) or the pitch (vibrato) of a `SampledRegion`.
*/
export class SampledOscillation {
    private readonly frequency: number;
    private readonly depth: number;
    private readonly sweep: number;

    /**
    @param inFrequency in hertz
    @param inDepth how far it goes from the middle: in semitones for a vibrato, and as a part of the loudness for a
    tremolo, which only takes from it
    @param inSweep the seconds from the start of the note until the whole depth
    */
    public constructor(inFrequency: number, inDepth: number, inSweep: number) {
        this.frequency = inFrequency;
        this.depth = inDepth;
        this.sweep = inSweep;
    }

    /**
    The one that moves nothing
    */
    public static still(): SampledOscillation {
        return new SampledOscillation(0.0, 0.0, 0.0);
    }

    public isStill(): boolean {
        return this.depth === 0.0 || this.frequency === 0.0;
    }

    public getFrequency(): number {
        return this.frequency;
    }

    public getDepth(): number {
        return this.depth;
    }

    public getSweep(): number {
        return this.sweep;
    }

    /**
    The part of the whole depth, from -1 to 1, at a second of the note
    */
    public valueAt(second: number): number {
        const part = second < this.sweep ? second / this.sweep : 1.0;
        return part * Math.sin(2.0 * Math.PI * this.frequency * second);
    }
}
