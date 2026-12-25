import type { ArrayList } from "../../../../java/util/ArrayList.js";
import { GeneralMidi } from "./GeneralMidi.js";
import type { MidiEngine } from "./MidiEngine.js";
import { MidiEvent } from "./MidiEvent.js";
import { MidiEventCommand } from "./MidiEventCommand.js";
import { MidiEventController } from "./MidiEventController.js";
import { MidiPlayer } from "./MidiPlayer.js";
import type { MidiSequence } from "./MidiSequence.js";
import type { MidiSynthesizer } from "./MidiSynthesizer.js";
import { MidiTempoMap } from "./MidiTempoMap.js";
import type { SoundDevice } from "../sound/SoundDevice.js";
import type { SoundSource } from "../sound/SoundSource.js";

/**
Port of `vsdk.toolkit.media.music.MidiSequencer`.

The `MidiEngine` of a `MidiSynthesizer` and a `SoundDevice`, which it opens
while it plays: it is the source of its samples, and gives each event to the
synthesizer at its frame. The notes that started before the position from which
it plays are not heard.

It can loop: the sequence starts again at its last event, in the same samples,
and the notes that were released fade over its start.

The thread of the device calls `fill`, so the music does not wait for what the
thread of the player does.
*/
export class MidiSequencer implements MidiEngine, SoundSource {
    public static readonly SAMPLE_RATE = 44100;
    public static readonly STEREO = 2;

    /// The periods of a second: how often the device asks for samples
    public static readonly PERIODS_PER_SECOND = 50;

    /// The periods given to the device that are not heard yet
    public static readonly PERIODS_AHEAD = 2;
    private readonly synthesizer: MidiSynthesizer;
    private readonly device: SoundDevice;
    private readonly events: ArrayList<MidiEvent>;

    /// The second of each event
    private readonly times: Float64Array;
    private readonly volumes: number[];
    private readonly pans: number[];
    private readonly audible: boolean[];
    private playing: boolean;
    private looping: boolean;

    /// The first event that was not given to the synthesizer
    private nextEvent: number;

    /// Where the samples given to the device start, in seconds (before 0 when the sequence started again in them), and
    /// their frames
    private start: number;
    private framesGiven: number;

    /// When the device asked for the last ones, in milliseconds
    private lastFillTime: number;

    /**
    The device is of this sequencer, which opens it and closes it
    */
    public constructor(sequence: MidiSequence, inSynthesizer: MidiSynthesizer, inDevice: SoundDevice) {
        this.synthesizer = inSynthesizer;
        this.device = inDevice;
        this.events = sequence.getEventsInOrder();
        this.times = new Float64Array(this.events.size());
        const map = new MidiTempoMap(sequence);
        for (let i = 0; i < this.times.length; i++) {
            this.times[i] = map.getSeconds(this.events.get(i).getTick());
        }
        this.volumes = new Array<number>(GeneralMidi.CHANNELS).fill(MidiPlayer.OF_THE_SEQUENCE);
        this.pans = new Array<number>(GeneralMidi.CHANNELS).fill(MidiPlayer.OF_THE_SEQUENCE);
        this.audible = new Array<boolean>(GeneralMidi.CHANNELS).fill(true);
        this.playing = false;
        this.looping = false;
        this.nextEvent = 0;
        this.start = 0.0;
        this.framesGiven = 0;
        this.lastFillTime = 0;
    }

    public play(second: number): boolean {
        this.goTo(second);
        if (this.isPlaying()) {
            return true;
        }
        this.playing = this.device.open(
            MidiSequencer.SAMPLE_RATE,
            MidiSequencer.STEREO,
            MidiSequencer.SAMPLE_RATE / MidiSequencer.PERIODS_PER_SECOND,
            this,
        );
        return this.playing;
    }

    /**
    The synthesizer is silenced too: the one of another program goes on with its
    notes when nobody asks for samples
    */
    public stop(): void {
        if (this.playing) {
            this.start = this.getPosition();
            this.playing = false;
            this.device.close();
            this.synthesizer.reset(MidiSequencer.SAMPLE_RATE);
        }
    }

    public isPlaying(): boolean {
        return this.playing && this.device.isOpen();
    }

    public getPosition(): number {
        return this.playing ? this.getHeardPosition() : this.start;
    }

    /**
    The samples given without the ones that wait in the device, and what passed
    since they were given, so that the position does not go from period to period
    */
    private getHeardPosition(): number {
        if (this.framesGiven === 0) {
            return this.start;
        }
        const rate = Math.max(1, this.device.getSampleRate());
        const period = this.device.getFramesPerPeriod() / rate;
        const since = (performance.now() - this.lastFillTime) * 0.001;
        const position =
            this.start +
            Math.max(0.0, this.framesGiven / rate - MidiSequencer.PERIODS_AHEAD * period + Math.min(period, since));
        // The end of the sequence is heard yet when the samples given are of its start
        return position < 0.0 ? position + this.times[this.times.length - 1]! : position;
    }

    /**
    Whether the sequence starts again when it ends, without a silence between
    */
    public setLooping(inLooping: boolean): void {
        this.looping = inLooping;
    }

    public setVolume(channel: number, volume: number): void {
        this.volumes[channel] = volume;
        this.changeMixerValue(channel, MidiEventController.VOLUME, volume, GeneralMidi.DEFAULT_VOLUME);
    }

    public setPan(channel: number, pan: number): void {
        this.pans[channel] = pan;
        this.changeMixerValue(channel, MidiEventController.PAN, pan, GeneralMidi.CENTERED_PAN);
    }

    private changeMixerValue(
        channel: number,
        controller: MidiEventController,
        value: number,
        defaultValue: number,
    ): void {
        if (this.playing) {
            this.synthesizer.processEvent(
                MidiEvent.ofController(
                    0,
                    channel,
                    controller,
                    value === MidiPlayer.OF_THE_SEQUENCE ? this.findValue(channel, controller, defaultValue) : value,
                ),
            );
        }
    }

    public setAudible(channel: number, inAudible: boolean): void {
        this.audible[channel] = inAudible;
        this.synthesizer.setChannelAudible(channel, inAudible);
    }

    /**
    The value that the events given before left in a controller
    */
    private findValue(channel: number, controller: MidiEventController, defaultValue: number): number {
        for (let i = this.nextEvent - 1; i >= 0; i--) {
            const event = this.events.get(i);
            if (event.getChannel() === channel && event.getController() === controller) {
                return event.getData(1);
            }
        }
        return defaultValue;
    }

    private goTo(seconds: number): void {
        this.start = seconds;
        this.framesGiven = 0;
        this.nextEvent = 0;
        this.prepare();
    }

    /**
    The synthesizer as the events before the position leave it
    */
    private prepare(): void {
        this.synthesizer.reset(this.device.isOpen() ? this.device.getSampleRate() : MidiSequencer.SAMPLE_RATE);
        for (let channel = 0; channel < GeneralMidi.CHANNELS; channel++) {
            this.synthesizer.setChannelAudible(channel, this.audible[channel]!);
            this.giveMixerValue(channel, MidiEventController.VOLUME, this.volumes[channel]!);
            this.giveMixerValue(channel, MidiEventController.PAN, this.pans[channel]!);
        }
        while (this.nextEvent < this.times.length && this.times[this.nextEvent]! < this.start) {
            const event = this.events.get(this.nextEvent);
            if (!event.isKeyPress() && !event.isKeyRelease()) {
                this.give(event);
            }
            this.nextEvent++;
        }
    }

    private giveMixerValue(channel: number, controller: MidiEventController, value: number): void {
        if (value !== MidiPlayer.OF_THE_SEQUENCE) {
            this.synthesizer.processEvent(MidiEvent.ofController(0, channel, controller, value));
        }
    }

    /**
    Gives an event to the synthesizer, but a volume or a pan of a channel that
    has its own
    */
    private give(event: MidiEvent): void {
        if (!event.isOfChannel()) {
            return;
        }
        const channel = event.getChannel();
        if (
            (event.getController() === MidiEventController.VOLUME &&
                this.volumes[channel]! !== MidiPlayer.OF_THE_SEQUENCE) ||
            (event.getController() === MidiEventController.PAN && this.pans[channel]! !== MidiPlayer.OF_THE_SEQUENCE)
        ) {
            return;
        }
        this.synthesizer.processEvent(event);
    }

    /**
    The next frames: the ones up to each event, and the event
    */
    /// BORROW: `samplesRef`: valid during the call
    public fill(samplesRef: Int16Array, frames: number): void {
        const rate = this.device.getSampleRate();
        if (this.framesGiven === 0) {
            // The rate of the device is known only after it is open
            this.nextEvent = 0;
            this.prepare();
        }
        let given = 0;
        while (given < frames) {
            while (
                this.nextEvent < this.times.length &&
                this.frameOf(this.nextEvent, rate) <= this.framesGiven + given
            ) {
                this.give(this.events.get(this.nextEvent));
                this.nextEvent++;
            }
            if (
                this.looping &&
                this.nextEvent > 0 &&
                this.nextEvent === this.times.length &&
                this.times[this.nextEvent - 1]! > 0.0
            ) {
                this.startAgain(this.framesGiven + given, rate);
                continue;
            }
            let count = frames - given;
            if (this.nextEvent < this.times.length) {
                count = Math.trunc(Math.min(count, this.frameOf(this.nextEvent, rate) - this.framesGiven - given));
            }
            this.synthesizer.render(samplesRef, given, count);
            given += count;
        }
        this.framesGiven += frames;
        this.lastFillTime = performance.now();
    }

    /**
    The first event is in a frame of the samples given, and the channels have the
    values of General MIDI. The synthesizer is not reset, which would cut the notes
    that fade.
    */
    private startAgain(frame: number, rate: number): void {
        this.start = -frame / rate;
        this.nextEvent = 0;
        for (let channel = 0; channel < GeneralMidi.CHANNELS; channel++) {
            this.give(MidiEvent.ofController(0, channel, MidiEventController.ALL_NOTES_OFF, 0));
            this.give(MidiEvent.ofController(0, channel, MidiEventController.VOLUME, GeneralMidi.DEFAULT_VOLUME));
            this.give(MidiEvent.ofController(0, channel, MidiEventController.EXPRESSION, GeneralMidi.FULL_EXPRESSION));
            this.give(MidiEvent.ofController(0, channel, MidiEventController.PAN, GeneralMidi.CENTERED_PAN));
            this.give(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, channel, 0, 0));
            this.give(MidiEvent.ofChannel(0, MidiEventCommand.PITCH_BEND, channel, 0, GeneralMidi.CENTERED_BEND >> 7));
        }
    }

    private frameOf(event: number, rate: number): number {
        return Math.ceil((this.times[event]! - this.start) * rate);
    }

    /**
    The channels change while they are heard
    */
    public isLive(): boolean {
        return true;
    }
}
