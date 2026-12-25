import { GeneralMidi } from "./GeneralMidi.js";
import type { MidiEngine } from "./MidiEngine.js";
import type { MidiOutput } from "./MidiOutput.js";
import { MidiPlayerState } from "./MidiPlayerState.js";
import type { MidiSequence } from "./MidiSequence.js";
import { MidiTempoMap } from "./MidiTempoMap.js";

/**
Port of `vsdk.toolkit.media.music.MidiPlayer`.

Plays a `MidiSequence` in a `MidiOutput`: it pauses, stops and goes to any
position. The sound is made by the `MidiEngine` of the output, in a thread of
its own.

Each channel has a mixer over the sequence: a volume and a pan, the ones that
the sequence gives (`OF_THE_SEQUENCE`) until others are set, and whether it is
heard.

Its methods are of one thread.
*/
export class MidiPlayer {
    /// The seconds after the last event, while the last notes fade
    public static readonly TAIL = 1.0;

    /// The volume and the pan of a channel that follows the events
    public static readonly OF_THE_SEQUENCE = -1;
    private readonly sequence: MidiSequence;
    private readonly duration: number;
    private readonly volumes: number[];
    private readonly pans: number[];
    private readonly audible: boolean[];
    /// OWN: part of this object until `MidiPlayer.setOutput`
    private engine: MidiEngine;
    private state: MidiPlayerState;

    /// The second where it plays from when it does not play
    private start: number;

    public constructor(inSequence: MidiSequence, output: MidiOutput) {
        this.sequence = inSequence;
        this.duration = new MidiTempoMap(inSequence).getSeconds(inSequence.getLastTick());
        this.volumes = new Array<number>(GeneralMidi.CHANNELS).fill(MidiPlayer.OF_THE_SEQUENCE);
        this.pans = new Array<number>(GeneralMidi.CHANNELS).fill(MidiPlayer.OF_THE_SEQUENCE);
        this.audible = new Array<boolean>(GeneralMidi.CHANNELS).fill(true);
        this.engine = output.createEngine(inSequence);
        this.state = MidiPlayerState.STOPPED;
        this.start = 0.0;
    }

    /**
    Changes where the music is heard, and goes on there from the same position
    */
    public setOutput(output: MidiOutput): void {
        const playing = this.state === MidiPlayerState.PLAYING;
        this.pause();
        this.engine = output.createEngine(this.sequence);
        for (let i = 0; i < GeneralMidi.CHANNELS; i++) {
            this.engine.setVolume(i, this.volumes[i]!);
            this.engine.setPan(i, this.pans[i]!);
            this.engine.setAudible(i, this.audible[i]!);
        }
        if (playing) {
            this.play();
        }
    }

    /**
    The seconds of the sequence, from 0 to its last event
    */
    public getDuration(): number {
        return this.duration;
    }

    public getState(): MidiPlayerState {
        return this.state;
    }

    /**
    The second that is heard now
    */
    public getPosition(): number {
        return this.state === MidiPlayerState.PLAYING ? Math.min(this.duration, this.engine.getPosition()) : this.start;
    }

    /**
    Plays from the position, or from the start when it is the end. False when
    nothing plays it.
    */
    public play(): boolean {
        if (this.state === MidiPlayerState.PLAYING) {
            return true;
        }
        if (this.start >= this.duration) {
            this.start = 0.0;
        }
        if (!this.engine.play(this.start)) {
            return false;
        }
        this.state = MidiPlayerState.PLAYING;
        return true;
    }

    public pause(): void {
        if (this.state === MidiPlayerState.PLAYING) {
            this.start = this.getPosition();
            this.engine.stop();
            this.state = MidiPlayerState.PAUSED;
        }
    }

    /**
    Stops at the start
    */
    public stop(): void {
        this.engine.stop();
        this.start = 0.0;
        this.state = MidiPlayerState.STOPPED;
    }

    /**
    Goes to a second of the sequence, and goes on from there when it plays
    */
    public seek(seconds: number): void {
        this.start = Math.max(0.0, Math.min(this.duration, seconds));
        if (this.state === MidiPlayerState.PLAYING) {
            this.engine.play(this.start);
        } else if (this.start > 0.0) {
            this.state = MidiPlayerState.PAUSED;
        }
    }

    /**
    Stops when the sequence ended, or the engine did: to be called while it
    plays, once in a frame of what shows it
    */
    public update(): void {
        if (
            this.state === MidiPlayerState.PLAYING &&
            (!this.engine.isPlaying() || this.engine.getPosition() >= this.duration + MidiPlayer.TAIL)
        ) {
            this.stop();
        }
    }

    public dispose(): void {
        this.stop();
    }

    /**
    The volume set to a channel, from 0 to 127, or OF_THE_SEQUENCE
    */
    public getVolume(channel: number): number {
        return this.volumes[channel]!;
    }

    public setVolume(channel: number, volume: number): void {
        this.volumes[channel] = volume;
        this.engine.setVolume(channel, volume);
    }

    /**
    The pan set to a channel, from 0 (left) to 127 (right), or
    OF_THE_SEQUENCE
    */
    public getPan(channel: number): number {
        return this.pans[channel]!;
    }

    public setPan(channel: number, pan: number): void {
        this.pans[channel] = pan;
        this.engine.setPan(channel, pan);
    }

    public setAudible(channel: number, inAudible: boolean): void {
        this.audible[channel] = inAudible;
        this.engine.setAudible(channel, inAudible);
    }

    public isAudible(channel: number): boolean {
        return this.audible[channel]!;
    }
}
