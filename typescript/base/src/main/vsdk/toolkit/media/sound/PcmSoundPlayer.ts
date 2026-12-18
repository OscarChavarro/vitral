import type { PcmSound } from "./PcmSound.js";
import type { PcmSoundOutput } from "./PcmSoundOutput.js";

/**
Port of `vsdk.toolkit.media.sound.PcmSoundPlayer`.

A player of a `PcmSound`: it plays, pauses, stops and goes to a position, and
tells its state and its position. It does not depend on any platform: the
sound is heard through a `PcmSoundOutput`, which only plays from a position
to the end. A `MediaPlayerBar` shows it, and a `MediaPlayerBarController`
controls it with the pointer.

The end of the sound is found when the state or the position are asked, so
that no thread of the output calls the player: every method is called from
one thread.
*/
export class PcmSoundPlayer {
    public static readonly STOPPED = 0;
    public static readonly PLAYING = 1;
    public static readonly PAUSED = 2;

    private readonly sound: PcmSound;
    private readonly output: PcmSoundOutput;
    private state: number;
    /** Where it is when it does not play */
    private restPosition: number;

    /** The output is of this player: `dispose` disposes it */
    public constructor(inSound: PcmSound, inOutput: PcmSoundOutput) {
        this.sound = inSound;
        this.output = inOutput;
        this.state = PcmSoundPlayer.STOPPED;
        this.restPosition = 0.0;
    }

    public getSound(): PcmSound {
        return this.sound;
    }

    /** The length of the sound, in seconds */
    public getDuration(): number {
        return this.sound.getDuration();
    }

    /** STOPPED, PLAYING or PAUSED; a sound that plays to its end is STOPPED */
    public getState(): number {
        if (this.state === PcmSoundPlayer.PLAYING && !this.output.isPlaying()) {
            this.stop();
        }
        return this.state;
    }

    /** Where the sound is, in seconds from its start: 0 when it is stopped, where it was paused when it is paused */
    public getPosition(): number {
        return this.getState() === PcmSoundPlayer.PLAYING ? this.inside(this.output.getPosition()) : this.restPosition;
    }

    private inside(seconds: number): number {
        return Math.max(0.0, Math.min(this.getDuration(), seconds));
    }

    /**
    Plays from the position, or from the start when it is stopped or at the
    end. False when the sound is empty or the platform can not play it; the
    state is then kept.
    */
    public play(): boolean {
        if (this.getState() === PcmSoundPlayer.PLAYING) {
            return true;
        }
        if (this.getDuration() <= 0.0) {
            return false;
        }
        const from = this.restPosition < this.getDuration() ? this.restPosition : 0.0;
        if (!this.output.start(from)) {
            return false;
        }
        this.restPosition = from;
        this.state = PcmSoundPlayer.PLAYING;
        return true;
    }

    /** Stops playing and keeps the position */
    public pause(): void {
        if (this.getState() !== PcmSoundPlayer.PLAYING) {
            return;
        }
        this.restPosition = this.getPosition();
        this.output.stop();
        this.state = PcmSoundPlayer.PAUSED;
    }

    /** Stops playing and goes back to the start */
    public stop(): void {
        this.output.stop();
        this.restPosition = 0.0;
        this.state = PcmSoundPlayer.STOPPED;
    }

    /**
    Goes to a position, in seconds from the start, kept inside the sound; it
    keeps playing when it plays, and a stopped sound is then paused there
    */
    public seek(seconds: number): void {
        const before = this.getState();
        this.restPosition = this.inside(seconds);
        if (before === PcmSoundPlayer.PLAYING) {
            this.output.stop();
            this.state = this.output.start(this.restPosition) ? PcmSoundPlayer.PLAYING : PcmSoundPlayer.PAUSED;
        } else if (before === PcmSoundPlayer.STOPPED && this.restPosition > 0.0) {
            this.state = PcmSoundPlayer.PAUSED;
        }
    }

    /** Stops playing and frees the resources of the output */
    public dispose(): void {
        this.stop();
        this.output.dispose();
    }
}
