import type { FmOperator } from "./FmOperator.js";
import { FmSynthesizerOperator } from "./FmSynthesizerOperator.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmEnvelopeCurve`.

How loud an `FmOperator` is in a note whose key is pressed for a while and then released, to draw its envelope
*/
export class FmEnvelopeCurve {
    /// The steps of a second: the envelopes of the chips change in milliseconds
    private static readonly STEPS_PER_SECOND = 1000;

    private readonly losses: number[];

    /**
    @param frequency the one of the note, in hertz: the high notes have shorter envelopes
    @param pressed the seconds that the key is pressed
    @param released the seconds shown after them
    */
    public constructor(data: FmOperator, frequency: number, pressed: number, released: number, points: number) {
        this.losses = new Array<number>(points).fill(0);
        const operator = new FmSynthesizerOperator();
        operator.start(data, FmEnvelopeCurve.STEPS_PER_SECOND, frequency);
        const release = Math.round(pressed * FmEnvelopeCurve.STEPS_PER_SECOND);
        const steps = Math.round((pressed + released) * FmEnvelopeCurve.STEPS_PER_SECOND);
        let point = 0;
        for (let i = 0; i <= steps && point < points; i++) {
            if (i === release) {
                operator.release();
            }
            while (point < points && point * steps <= i * (points - 1)) {
                this.losses[point] = operator.getLoss();
                point++;
            }
            operator.startBlock(1, 0.0);
        }
    }

    public getPointCount(): number {
        return this.losses.length;
    }

    /**
    The decibels under the maximum, up to FmSynthesizerOperator.SILENCE
    @param point from the press of the key, the first one, to the end of the release, the last one
    */
    public getLoss(point: number): number {
        return this.losses[point]!;
    }
}
