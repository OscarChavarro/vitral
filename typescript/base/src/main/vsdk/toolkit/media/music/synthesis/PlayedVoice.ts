/**
Port of `vsdk.toolkit.media.music.synthesis.PlayedVoice`.

A voice of a synthesizer, which plays a note, or a part of it: `MidiNotes` gives it the notes and the changes of their
channel.
*/
export abstract class PlayedVoice {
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
    Gives it a note, which the synthesizer starts then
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
        this.releaseSound();
    }

    /**
    What `release` does to the sound
    */
    public abstract releaseSound(): void;

    /**
    Ends the note at once
    */
    public abstract silence(): void;

    /**
    Whether the note is heard yet, or may be
    */
    public abstract isActive(): boolean;

    /**
    @param bend the semitones of the pitch bend of the channel
    */
    public abstract setBend(bend: number): void;

    /**
    The decibels that the velocity and the channel take from the note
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
