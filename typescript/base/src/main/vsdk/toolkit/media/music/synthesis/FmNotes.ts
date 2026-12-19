import type { FmInstrument } from "./FmInstrument.js";
import type { FmInstrumentBank } from "./FmInstrumentBank.js";
import type { FmPlayedVoice } from "./FmPlayedVoice.js";
import { FmSynthesizer } from "./FmSynthesizer.js";
import { FmSynthesizerOperator } from "./FmSynthesizerOperator.js";
import { GeneralMidi } from "../GeneralMidi.js";
import type { MidiEvent } from "../MidiEvent.js";
import { MidiEventCommand } from "../MidiEventCommand.js";
import { MidiEventController } from "../MidiEventController.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmNotes`.

Plays the messages of the 16 channels of MIDI with the voices of a synthesizer of FM and the instruments of an
`FmInstrumentBank`: one or two voices for each note, and the percussion of the channel 10. It keeps the program, the
controllers and the bend of each channel, and chooses which voice plays each note.

How a voice sounds is of each synthesizer.
*/
export class FmNotes {
    /// The decibels lost when a volume or a velocity is ten times lower
    private static readonly DECIBELS_PER_DECADE = 40.0;

    private readonly bank: FmInstrumentBank;
    private readonly voices: FmPlayedVoice[];
    private readonly programs: number[];
    private readonly volumes: number[];
    private readonly expressions: number[];
    private readonly pans: number[];
    /// The bend of each channel, in semitones
    private readonly bends: number[];
    private readonly audible: boolean[];
    private notesStarted: number;

    /**
    @param inVoices the ones of the synthesizer, which keeps them too
    */
    public constructor(inBank: FmInstrumentBank, inVoices: FmPlayedVoice[]) {
        this.bank = inBank;
        this.voices = inVoices;
        this.programs = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.volumes = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.expressions = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.pans = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.bends = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.audible = new Array<boolean>(GeneralMidi.CHANNELS).fill(false);
        for (let i = 0; i < GeneralMidi.CHANNELS; i++) {
            this.audible[i] = true;
        }
        this.notesStarted = 0;
    }

    /**
    Silence, with the values of General MIDI; the channels that are not audible stay so
    */
    public reset(): void {
        this.notesStarted = 0;
        for (let i = 0; i < this.voices.length; i++) {
            this.voices[i]!.release();
            this.voices[i]!.silence();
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
            this.startNote(channel, event.getData(0), event.getData(1));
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
                for (let i = 0; i < this.voices.length; i++) {
                    if (this.voices[i]!.isActive() && this.voices[i]!.getChannel() === channel) {
                        this.voices[i]!.setBend(this.bends[channel]!);
                    }
                }
                break;
            default:
                break;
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
                for (let i = 0; i < this.voices.length; i++) {
                    if (this.voices[i]!.getChannel() === channel) {
                        this.voices[i]!.release();
                        this.voices[i]!.silence();
                    }
                }
                break;
            default:
                break;
        }
    }

    private changePlaces(channel: number): void {
        for (let i = 0; i < this.voices.length; i++) {
            if (this.voices[i]!.isActive() && this.voices[i]!.getChannel() === channel) {
                this.voices[i]!.setPlace(this.pans[channel]!, this.audible[channel]!);
            }
        }
    }

    private changeLosses(channel: number): void {
        for (let i = 0; i < this.voices.length; i++) {
            if (this.voices[i]!.isActive() && this.voices[i]!.getChannel() === channel) {
                this.voices[i]!.setLoss(this.lossOf(channel, this.voices[i]!.getVelocity()));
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
            ? FmSynthesizerOperator.SILENCE
            : Math.min(FmSynthesizerOperator.SILENCE, -FmNotes.DECIBELS_PER_DECADE * Math.log10(part));
    }

    private startNote(channel: number, key: number, velocity: number): void {
        const percussion = channel === GeneralMidi.PERCUSSION_CHANNEL;
        if (percussion && !this.bank.hasPercussion(key)) {
            return;
        }
        this.releaseNotes(channel, key);
        const instrument = percussion ? this.bank.getPercussion(key) : this.bank.getProgram(this.programs[channel]!);
        this.startVoice(instrument, 0, channel, key, velocity);
        if (instrument.isDoubleVoice()) {
            this.startVoice(instrument, 1, channel, key, velocity);
        }
        this.notesStarted++;
    }

    private startVoice(instrument: FmInstrument, index: number, channel: number, key: number, velocity: number): void {
        const voice = this.findVoice();
        if (index > 0 && voice.isActive() && !voice.isReleased() && !voice.isSecond()) {
            // The note is heard without its second voice rather than another one lost
            return;
        }
        voice.take(channel, key, velocity, this.notesStarted, index > 0);
        voice.start(instrument.getVoice(index), FmSynthesizer.pitchOf(instrument, index, key), this.bends[channel]!);
        voice.setLoss(this.lossOf(channel, velocity));
        voice.setPlace(this.pans[channel]!, this.audible[channel]!);
    }

    /**
    The voice that is missed the least: one without a note, or else the oldest one of the released notes, of the second
    voices of the instruments, or of all of them
    */
    private findVoice(): FmPlayedVoice {
        let found = this.voices[0]!;
        for (let i = 1; i < this.voices.length; i++) {
            const better = FmNotes.worthOf(this.voices[i]!) - FmNotes.worthOf(found);
            if (better < 0 || (better === 0 && this.voices[i]!.getOrder() < found.getOrder())) {
                found = this.voices[i]!;
            }
        }
        return found;
    }

    private static worthOf(voice: FmPlayedVoice): number {
        if (!voice.isActive()) {
            return 0;
        }
        if (voice.isReleased()) {
            return 1;
        }
        return voice.isSecond() ? 2 : 3;
    }

    private releaseNotes(channel: number, key: number): void {
        for (let i = 0; i < this.voices.length; i++) {
            const voice = this.voices[i]!;
            if (voice.isActive() && !voice.isReleased() && voice.getChannel() === channel && voice.getKey() === key) {
                voice.release();
            }
        }
    }
}
