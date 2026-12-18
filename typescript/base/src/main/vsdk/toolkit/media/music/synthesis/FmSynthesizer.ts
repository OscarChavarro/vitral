import { MidiEventCommand } from "../MidiEventCommand.js";
import type { FmInstrument } from "./FmInstrument.js";
import type { FmInstrumentBank } from "./FmInstrumentBank.js";
import { FmSynthesizerOperator } from "./FmSynthesizerOperator.js";
import { FmSynthesizerVoice } from "./FmSynthesizerVoice.js";
import type { FmVoice } from "./FmVoice.js";
import { GeneralMidi } from "../GeneralMidi.js";
import type { MidiEvent } from "../MidiEvent.js";
import { MidiEventController } from "../MidiEventController.js";
import type { MidiSynthesizer } from "../MidiSynthesizer.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmSynthesizer`.

Plays MIDI by FM synthesis, the one of the cards of the games of the nineties
(Adlib, Sound Blaster...), with the instruments of an `FmInstrumentBank`: one or
two voices for each note, each one of a modulator and a carrier, and the
percussion of the channel 10.

It computes the waves of the operators with floating point numbers, with the
times and the depths of the chips of the OPL family. It is not an emulator of a
chip: it does not give its samples one by one, has more voices than it, and
places each channel anywhere between both sides.
*/
export class FmSynthesizer implements MidiSynthesizer {
    /// The notes at once, or half of them for the instruments of two voices
    public static readonly VOICES = 48;

    /// The samples with the same envelopes
    public static readonly BLOCK = 32;

    /// The gain of a voice: several of them are heard at once
    private static readonly VOICE_GAIN = 0.2;
    private static readonly TREMOLO_FREQUENCY = 3.7;
    private static readonly VIBRATO_FREQUENCY = 6.1;

    /// The decibels lost when a volume or a velocity is ten times lower
    private static readonly DECIBELS_PER_DECADE = 40.0;

    /// The frequency of the key 0
    private static readonly FIRST_FREQUENCY = 8.1758;
    private static readonly KEYS_OF_OCTAVE = 12;

    /// The keys that the chips play: the other ones go up or down by octaves to them
    private static readonly FIRST_KEY = 12;
    private static readonly LAST_KEY = 107;
    private readonly bank: FmInstrumentBank;
    private readonly voices: FmSynthesizerVoice[];
    private readonly programs: number[];
    private readonly volumes: number[];
    private readonly expressions: number[];
    private readonly pans: number[];

    /// The bend of each channel, in semitones
    private readonly bends: Float64Array;
    private readonly audible: boolean[];
    private readonly leftSide: Float64Array;
    private readonly rightSide: Float64Array;
    private sampleRate: number;
    private time: number;
    private notesStarted: number;

    public constructor(inBank: FmInstrumentBank) {
        this.bank = inBank;
        this.voices = [];
        for (let i = 0; i < FmSynthesizer.VOICES; i++) {
            this.voices.push(new FmSynthesizerVoice());
        }
        this.programs = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.volumes = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.expressions = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.pans = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        this.bends = new Float64Array(GeneralMidi.CHANNELS);
        this.audible = new Array<boolean>(GeneralMidi.CHANNELS).fill(false);
        for (let i = 0; i < GeneralMidi.CHANNELS; i++) {
            this.audible[i] = true;
        }
        this.leftSide = new Float64Array(FmSynthesizer.BLOCK);
        this.rightSide = new Float64Array(FmSynthesizer.BLOCK);
        this.sampleRate = 44100.0;
        this.time = 0.0;
        this.notesStarted = 0;
        this.reset(44100);
    }

    /**
    The frequency of a pitch, in semitones from the key 0
    */
    public static frequencyOf(pitch: number): number {
        return FmSynthesizer.FIRST_FREQUENCY * Math.pow(2.0, pitch / FmSynthesizer.KEYS_OF_OCTAVE);
    }

    public reset(inSampleRate: number): void {
        this.sampleRate = inSampleRate;
        this.time = 0.0;
        this.notesStarted = 0;
        for (let i = 0; i < FmSynthesizer.VOICES; i++) {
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
                for (let i = 0; i < FmSynthesizer.VOICES; i++) {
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
                break;
            case MidiEventController.ALL_NOTES_OFF:
                for (let key = 0; key < GeneralMidi.KEYS; key++) {
                    this.releaseNotes(channel, key);
                }
                break;
            case MidiEventController.ALL_SOUNDS_OFF:
                for (let i = 0; i < FmSynthesizer.VOICES; i++) {
                    if (this.voices[i]!.getChannel() === channel) {
                        this.voices[i]!.silence();
                    }
                }
                break;
            default:
                break;
        }
    }

    private changeLosses(channel: number): void {
        for (let i = 0; i < FmSynthesizer.VOICES; i++) {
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
            : Math.min(FmSynthesizerOperator.SILENCE, -FmSynthesizer.DECIBELS_PER_DECADE * Math.log10(part));
    }

    private startNote(channel: number, key: number, velocity: number): void {
        const percussion = channel === GeneralMidi.PERCUSSION_CHANNEL;
        if (percussion && !this.bank.hasPercussion(key)) {
            return;
        }
        this.releaseNotes(channel, key);
        const instrument = percussion ? this.bank.getPercussion(key) : this.bank.getProgram(this.programs[channel]!);
        this.startVoice(instrument, instrument.getFirstVoice(), channel, key, velocity, 0.0);
        if (instrument.isDoubleVoice()) {
            this.startVoice(instrument, instrument.getSecondVoice(), channel, key, velocity, instrument.getDetune());
        }
        this.notesStarted++;
    }

    private startVoice(
        instrument: FmInstrument,
        data: FmVoice,
        channel: number,
        key: number,
        velocity: number,
        detune: number,
    ): void {
        let sounded = (instrument.hasFixedKey() ? instrument.getFixedKey() : key) + data.getKeyOffset();
        while (sounded < FmSynthesizer.FIRST_KEY) {
            sounded += FmSynthesizer.KEYS_OF_OCTAVE;
        }
        while (sounded > FmSynthesizer.LAST_KEY) {
            sounded -= FmSynthesizer.KEYS_OF_OCTAVE;
        }
        const voice = this.findVoice();
        voice.start(
            data,
            channel,
            key,
            velocity,
            sounded + detune,
            this.bends[channel]!,
            this.sampleRate,
            this.notesStarted,
        );
        voice.setLoss(this.lossOf(channel, velocity));
    }

    /**
    A voice without a note, or else the one of the oldest released note, or of
    the oldest one
    */
    private findVoice(): FmSynthesizerVoice {
        let found = this.voices[0]!;
        for (let i = 0; i < FmSynthesizer.VOICES; i++) {
            const voice = this.voices[i]!;
            if (!voice.isActive()) {
                return voice;
            }
            if (voice.isReleased() === found.isReleased() ? voice.getOrder() < found.getOrder() : voice.isReleased()) {
                found = voice;
            }
        }
        return found;
    }

    private releaseNotes(channel: number, key: number): void {
        for (let i = 0; i < FmSynthesizer.VOICES; i++) {
            const voice = this.voices[i]!;
            if (voice.isActive() && !voice.isReleased() && voice.getChannel() === channel && voice.getKey() === key) {
                voice.release();
            }
        }
    }

    public render(samples: Int16Array, firstFrame: number, frames: number): void {
        for (let done = 0; done < frames; done += FmSynthesizer.BLOCK) {
            this.renderBlock(samples, firstFrame + done, Math.min(FmSynthesizer.BLOCK, frames - done));
        }
    }

    private renderBlock(samples: Int16Array, firstFrame: number, frames: number): void {
        for (let i = 0; i < frames; i++) {
            this.leftSide[i] = 0.0;
            this.rightSide[i] = 0.0;
        }
        const tremolo = 0.5 - 0.5 * Math.cos(2.0 * Math.PI * FmSynthesizer.TREMOLO_FREQUENCY * this.time);
        const vibrato = Math.sin(2.0 * Math.PI * FmSynthesizer.VIBRATO_FREQUENCY * this.time);
        for (let i = 0; i < FmSynthesizer.VOICES; i++) {
            const voice = this.voices[i]!;
            if (voice.isActive()) {
                const channel = voice.getChannel();
                // The same power at any place between both sides
                const angle = (0.5 * Math.PI * this.pans[channel]!) / GeneralMidi.LAST_VALUE;
                const gain = this.audible[channel]! ? FmSynthesizer.VOICE_GAIN : 0.0;
                voice.addTo(
                    this.leftSide,
                    this.rightSide,
                    frames,
                    gain * Math.cos(angle),
                    gain * Math.sin(angle),
                    tremolo,
                    vibrato,
                );
            }
        }
        for (let i = 0; i < frames; i++) {
            samples[2 * (firstFrame + i)] = FmSynthesizer.toSample(this.leftSide[i]!);
            samples[2 * (firstFrame + i) + 1] = FmSynthesizer.toSample(this.rightSide[i]!);
        }
        this.time += frames / this.sampleRate;
    }

    private static toSample(value: number): number {
        return Math.round(32767.0 * Math.max(-1.0, Math.min(1.0, value)));
    }
}
