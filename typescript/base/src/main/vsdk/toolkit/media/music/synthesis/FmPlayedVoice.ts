import type { FmVoice } from "./FmVoice.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmPlayedVoice`.

A voice of a synthesizer of FM, which plays one of the voices of the instrument of a note: `FmNotes` gives it the notes
and the changes of their channel.
*/
export abstract class FmPlayedVoice {
    private released: boolean;
    private channel: number;
    private key: number;
    private velocity: number;
    /// The order in which the notes started
    private order: number;
    /// Whether it plays the second voice of its instrument
    private second: boolean;

    public constructor() {
        this.released = true;
        this.channel = 0;
        this.key = 0;
        this.velocity = 0;
        this.order = 0;
        this.second = false;
    }

    /**
    Gives it a note, which `start` plays then
    */
    public take(inChannel: number, inKey: number, inVelocity: number, inOrder: number, inSecond: boolean): void {
        this.released = false;
        this.channel = inChannel;
        this.key = inKey;
        this.velocity = inVelocity;
        this.order = inOrder;
        this.second = inSecond;
    }

    /**
    The key of the note is released: it ends with its envelopes
    */
    public release(): void {
        this.released = true;
        this.releaseOperators();
    }

    /**
    Starts the note, instead of the one that it had
    @param pitch the semitones from the key 0 to what sounds, with the tuning of the voice and without the bend
    @param bend the semitones of the pitch bend of the channel
    */
    public abstract start(data: FmVoice, pitch: number, bend: number): void;

    public abstract releaseOperators(): void;

    /**
    Ends the note at once
    */
    public abstract silence(): void;

    /**
    Whether the note is heard yet, or may be
    */
    public abstract isActive(): boolean;

    public abstract setBend(bend: number): void;

    /**
    The decibels that the velocity and the channel take from the note: from the
    operators that are heard, since the level of a modulator is the color of the
    sound. The modulator that is heard loses the greater of its level and this
    loss, not both, as the sound driver of Doom does.
    */
    public abstract setLoss(decibels: number): void;

    /**
    @param pan from 0 (left) to 127 (right)
    @param audible whether the channel is heard: the note goes on in any case
    */
    public abstract setPlace(pan: number, audible: boolean): void;

    public isReleased(): boolean {
        return this.released;
    }

    public getChannel(): number {
        return this.channel;
    }

    public getKey(): number {
        return this.key;
    }

    public getVelocity(): number {
        return this.velocity;
    }

    public getOrder(): number {
        return this.order;
    }

    public isSecond(): boolean {
        return this.second;
    }
}
