import { SampledEnvelope } from "./SampledEnvelope.js";
import { SampledEnvelopeState } from "./SampledEnvelopeState.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.SampledEnvelopeCurve`.

How loud a note with a `SampledEnvelope` is while its key is pressed for a while and then released, to draw it
*/
export class SampledEnvelopeCurve {
    private readonly losses: number[];

    /**
    @param pressed the seconds that the key is pressed
    @param released the seconds shown after them
    @param endsWithKey whether the release of the key is heard
    */
    public constructor(
        envelope: SampledEnvelope,
        pressed: number,
        released: number,
        endsWithKey: boolean,
        points: number,
    ) {
        this.losses = new Array<number>(points).fill(0);
        const state = new SampledEnvelopeState();
        state.start(envelope);
        let second = 0.0;
        for (let i = 0; i < points; i++) {
            const next = ((pressed + released) * i) / Math.max(1, points - 1);
            if (endsWithKey && !state.isReleased() && next >= pressed) {
                state.advance(pressed - second);
                state.release();
                second = pressed;
            }
            state.advance(next - second);
            second = next;
            this.losses[i] = state.isEnded() ? SampledEnvelope.SILENCE : state.getLoss();
        }
    }

    public getPointCount(): number {
        return this.losses.length;
    }

    /**
    The decibels that are lost, up to SampledEnvelope.SILENCE
    @param point from the press of the key, the first one, to the end of the release, the last one
    */
    public getLoss(point: number): number {
        return this.losses[point]!;
    }
}
