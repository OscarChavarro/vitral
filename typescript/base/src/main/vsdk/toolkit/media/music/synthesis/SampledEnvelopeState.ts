import { SampledEnvelope } from "./SampledEnvelope.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.SampledEnvelopeState`.

Where a note is in its `SampledEnvelope`
*/
export class SampledEnvelopeState {
    private envelope!: SampledEnvelope;
    /// The decibels that the note loses, and the level where it goes
    private loss!: number;
    private level!: number;
    private released!: boolean;
    private ended: boolean;

    /**
    Of a note that ended
    */
    public constructor() {
        this.start(SampledEnvelope.flat());
        this.ended = true;
    }

    /**
    A note starts, instead of the one that it had
    */
    public start(inEnvelope: SampledEnvelope): void {
        this.envelope = inEnvelope;
        this.loss = SampledEnvelope.SILENCE;
        this.level = 0;
        this.released = false;
        this.ended = false;
    }

    /**
    The key is released, once
    */
    public release(): void {
        if (!this.released) {
            this.released = true;
            this.level = Math.max(this.level, SampledEnvelope.RELEASED_LEVEL);
        }
    }

    public advance(seconds: number): void {
        let left = seconds;
        while (this.level < SampledEnvelope.LEVELS && left > 0.0) {
            if (this.envelope.isHeld() && !this.released && this.level > SampledEnvelope.HELD_LEVEL) {
                return;
            }
            const way = this.envelope.getLevel(this.level) - this.loss;
            const reach = this.envelope.getSpeed(this.level) * left;
            if (Math.abs(way) > reach) {
                this.loss += way > 0.0 ? reach : -reach;
                // A release that does not move would never end
                this.ended = this.ended || (this.released && reach === 0.0);
                return;
            }
            left -= way === 0.0 ? 0.0 : Math.abs(way) / this.envelope.getSpeed(this.level);
            this.loss = this.envelope.getLevel(this.level);
            this.level++;
        }
        if (this.level >= SampledEnvelope.LEVELS && (this.released || this.loss >= SampledEnvelope.UNHEARD)) {
            this.ended = true;
        }
    }

    /**
    The decibels that the note loses now, up to SampledEnvelope.SILENCE
    */
    public getLoss(): number {
        return this.loss;
    }

    public isReleased(): boolean {
        return this.released;
    }

    /**
    Whether the note is not heard any more
    */
    public isEnded(): boolean {
        return this.ended;
    }
}
