import { GeneralMidi } from "../GeneralMidi.js";
import type { MidiEvent } from "../MidiEvent.js";
import { MidiEventCommand } from "../MidiEventCommand.js";
import { MidiEventController } from "../MidiEventController.js";
import type { PlayedVoice } from "./PlayedVoice.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.MidiNotes`.

Plays the messages of the 16 channels of MIDI with the voices of a synthesizer. It keeps the program, the controllers
and the bend of each channel, and chooses which voice plays each note.

Which instrument plays a note is of each family of synthesizers (`FmNotes`, `SampledNotes`), and how a voice sounds, of
each synthesizer.
*/
export abstract class MidiNotes {
    /// The decibels that leave a note in silence
    public static readonly SILENCE = 96.0;
    /// What `takeVoice` gives when the note has to do without the voice
    protected static readonly NO_VOICE = -1;

    /// The decibels lost when a volume or a velocity is ten times lower
    private static readonly DECIBELS_PER_DECADE = 40.0;

    private readonly voiceCount: number;
    private readonly programs: number[];
    private readonly volumes: number[];
    private readonly expressions: number[];
    private readonly pans: number[];
    /// The bend of each channel, in semitones
    private readonly bends: number[];
    private readonly audible: boolean[];
    private notesStarted: number;

    protected constructor(inVoiceCount: number) {
        this.voiceCount = inVoiceCount;
        this.programs = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.volumes = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.expressions = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.pans = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.bends = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.audible = new Array<boolean>(GeneralMidi.CHANNELS).fill(false);
        this.notesStarted = 0;
        for (let i = 0; i < GeneralMidi.CHANNELS; i++) {
            this.audible[i] = true;
        }
    }

    private changeController(channel: number, controller: MidiEventController, value: number): void {
        switch (controller) {
            case MidiEventController.VOLUME:
                this.volumes[channel] = value;
                this.changeLosses(channel);
                break;
            case MidiEventController.EXPRESSION:
                this.expressions[channel] = value;
                this.changeLosses(channel);
                break;
            case MidiEventController.PAN:
                this.pans[channel] = value;
                this.changePlaces(channel);
                break;
            case MidiEventController.ALL_NOTES_OFF:
                for (let key = 0; key < GeneralMidi.KEYS; key++) {
                    this.releaseNotes(channel, key);
                }
                break;
            case MidiEventController.ALL_SOUNDS_OFF:
                for (let i = 0; i < this.voiceCount; i++) {
                    if (this.getPlayedVoice(i).getChannel() === channel) {
                        this.getPlayedVoice(i).release();
                        this.getPlayedVoice(i).silence();
                    }
                }
                break;
            default:
                break;
        }
    }

    private changePlaces(channel: number): void {
        for (let i = 0; i < this.voiceCount; i++) {
            if (this.getPlayedVoice(i).isActive() && this.getPlayedVoice(i).getChannel() === channel) {
                this.getPlayedVoice(i).setPlace(this.pans[channel]!, this.audible[channel]!);
            }
        }
    }

    private changeLosses(channel: number): void {
        for (let i = 0; i < this.voiceCount; i++) {
            if (this.getPlayedVoice(i).isActive() && this.getPlayedVoice(i).getChannel() === channel) {
                this.getPlayedVoice(i).setLoss(this.lossOf(channel, this.getPlayedVoice(i).getVelocity()));
            }
        }
    }

    /**
    The decibels that a velocity, and the volume and the expression of a channel,
    take from a note
    */
    private lossOf(channel: number, velocity: number): number {
        const part =
            (velocity * this.volumes[channel]! * this.expressions[channel]!) /
            (GeneralMidi.LAST_VALUE * GeneralMidi.LAST_VALUE * GeneralMidi.LAST_VALUE);
        return part <= 0.0
            ? MidiNotes.SILENCE
            : Math.min(MidiNotes.SILENCE, -MidiNotes.DECIBELS_PER_DECADE * Math.log10(part));
    }

    /**
    The voice that is missed the least: one without a note, or else the oldest one of the released notes, of the second
    voices of the instruments, or of all of them
    */
    private findVoice(): number {
        let found = 0;
        for (let i = 1; i < this.voiceCount; i++) {
            const better = MidiNotes.worthOf(this.getPlayedVoice(i)) - MidiNotes.worthOf(this.getPlayedVoice(found));
            if (
                better < 0 ||
                (better === 0 && this.getPlayedVoice(i).getOrder() < this.getPlayedVoice(found).getOrder())
            ) {
                found = i;
            }
        }
        return found;
    }

    private static worthOf(voice: PlayedVoice): number {
        if (!voice.isActive()) {
            return 0;
        }
        if (voice.isReleased()) {
            return 1;
        }
        return voice.isSecond() ? 2 : 3;
    }

    private releaseNotes(channel: number, key: number): void {
        for (let i = 0; i < this.voiceCount; i++) {
            const voice = this.getPlayedVoice(i);
            if (voice.isActive() && !voice.isReleased() && voice.getChannel() === channel && voice.getKey() === key) {
                voice.release();
            }
        }
    }

    /**
    A voice of the synthesizer, from 0 to its count
    */
    protected abstract getPlayedVoice(index: number): PlayedVoice;

    /**
    Plays a note with the instrument that the channel has for it, or does nothing when there is none: each voice of it
    is taken (`takeVoice`), started and settled (`settleVoice`)
    */
    protected abstract startNote(channel: number, key: number, velocity: number): void;

    /**
    A voice for a note, which is of the note from now on, or NO_VOICE: a note is heard without its second voice rather
    than another one lost
    */
    protected takeVoice(channel: number, key: number, velocity: number, second: boolean): number {
        const index = this.findVoice();
        const voice = this.getPlayedVoice(index);
        if (second && voice.isActive() && !voice.isReleased() && !voice.isSecond()) {
            return MidiNotes.NO_VOICE;
        }
        voice.take(channel, key, velocity, this.notesStarted, second);
        return index;
    }

    /**
    Gives a voice that was started the volume and the place of its channel
    */
    protected settleVoice(index: number): void {
        const voice = this.getPlayedVoice(index);
        const channel = voice.getChannel();
        voice.setLoss(this.lossOf(channel, voice.getVelocity()));
        voice.setPlace(this.pans[channel]!, this.audible[channel]!);
    }

    protected getProgram(channel: number): number {
        return this.programs[channel]!;
    }

    protected getBend(channel: number): number {
        return this.bends[channel]!;
    }

    /**
    Silence, with the values of General MIDI; the channels that are not audible stay so
    */
    public reset(): void {
        this.notesStarted = 0;
        for (let i = 0; i < this.voiceCount; i++) {
            this.getPlayedVoice(i).release();
            this.getPlayedVoice(i).silence();
        }
        for (let i = 0; i < GeneralMidi.CHANNELS; i++) {
            this.programs[i] = 0;
            this.volumes[i] = GeneralMidi.DEFAULT_VOLUME;
            this.expressions[i] = GeneralMidi.FULL_EXPRESSION;
            this.pans[i] = GeneralMidi.CENTERED_PAN;
            this.bends[i] = 0.0;
        }
    }

    public setChannelAudible(channel: number, inAudible: boolean): void {
        this.audible[channel] = inAudible;
        this.changePlaces(channel);
    }

    public processEvent(event: MidiEvent): void {
        const channel = event.getChannel();
        if (event.isKeyPress()) {
            this.releaseNotes(channel, event.getData(0));
            this.startNote(channel, event.getData(0), event.getData(1));
            this.notesStarted++;
            return;
        }
        if (event.isKeyRelease()) {
            this.releaseNotes(channel, event.getData(0));
            return;
        }
        switch (event.getCommand()) {
            case MidiEventCommand.PROGRAM_CHANGE:
                this.programs[channel] = event.getData(0);
                break;
            case MidiEventCommand.CONTROL_CHANGE:
                this.changeController(channel, event.getController(), event.getData(1));
                break;
            case MidiEventCommand.PITCH_BEND:
                this.bends[channel] =
                    ((event.getBend() - GeneralMidi.CENTERED_BEND) * GeneralMidi.BEND_RANGE) /
                    GeneralMidi.CENTERED_BEND;
                for (let i = 0; i < this.voiceCount; i++) {
                    if (this.getPlayedVoice(i).isActive() && this.getPlayedVoice(i).getChannel() === channel) {
                        this.getPlayedVoice(i).setBend(this.bends[channel]!);
                    }
                }
                break;
            default:
                break;
        }
    }
}
