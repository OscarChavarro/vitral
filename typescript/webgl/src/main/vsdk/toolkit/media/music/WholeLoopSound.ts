import type { SampledRegion } from "@vitral/base";

/**
The samples of a `SampledRegion` with a loop of one way between two whole frames, for the synthesizers that have no
other one, such as FluidSynth: a loop of both ways is written forward and backward, and one whose length has a part of a
frame is written several times, until its length is almost a whole number, so that it is in tune.
*/
export class WholeLoopSound {
    /** The parts of a frame of the loops are sixteenths in the files: with so many turns any loop has a whole length */
    private static readonly MAXIMUM_TURNS = 16;
    /** A third of a hundredth of a semitone, which nobody hears */
    private static readonly TOLERANCE = 0.0002;

    private readonly samples: Int16Array;
    private readonly loopStart: number;
    private readonly loopEnd: number;

    public constructor(region: SampledRegion) {
        if (!region.hasLoop()) {
            this.samples = region.getSamples();
            this.loopStart = 0;
            this.loopEnd = 0;
            return;
        }
        const turn = region.getLoopLength();
        let turns = 1;
        while (
            turns < WholeLoopSound.MAXIMUM_TURNS &&
            WholeLoopSound.errorOf(turns * turn) > WholeLoopSound.TOLERANCE
        ) {
            turns++;
        }
        const length = Math.max(1, Math.round(turns * turn));
        this.loopStart = Math.ceil(region.getLoopStart());
        this.loopEnd = this.loopStart + length;
        this.samples = new Int16Array(this.loopEnd);
        this.samples.set(region.getSamples().subarray(0, this.loopStart));
        const step = (turns * turn) / length;
        const first = this.loopStart - region.getLoopStart();
        for (let i = 0; i < length; i++) {
            this.samples[this.loopStart + i] = WholeLoopSound.sampleAt(region, (first + i * step) % turn);
        }
    }

    private static errorOf(length: number): number {
        return Math.abs(Math.round(length) - length) / length;
    }

    /** The sample of a place of a turn of the loop, between two of the region. */
    private static sampleAt(region: SampledRegion, place: number): number {
        const turn = region.getLoopLength();
        const back = region.isLoopedBothWays() && place > 0.5 * turn;
        const position = region.getLoopStart() + (back ? turn - place : place);
        const samples = region.getSamples();
        const frame = Math.floor(position);
        const part = position - frame;
        const at = (index: number): number => samples[Math.max(0, Math.min(samples.length - 1, index))]!;
        const here = at(frame);
        const next = at(frame + 1);
        const slope = 0.5 * (next - at(frame - 1));
        const nextSlope = 0.5 * (at(frame + 2) - here);
        const difference = here - next;
        const value =
            (((2.0 * difference + slope + nextSlope) * part - 3.0 * difference - 2.0 * slope - nextSlope) * part +
                slope) *
                part +
            here;
        return Math.max(-32768, Math.min(32767, Math.round(value)));
    }

    public getSamples(): Int16Array {
        return this.samples;
    }

    /** The first frame of the loop; the same as its end without a loop. */
    public getLoopStart(): number {
        return this.loopStart;
    }

    /** The frame after the last one of the loop. */
    public getLoopEnd(): number {
        return this.loopEnd;
    }
}
