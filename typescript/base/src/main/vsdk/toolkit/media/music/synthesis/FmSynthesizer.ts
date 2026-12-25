import type { FmInstrument } from "./FmInstrument.js";
import type { FmInstrumentBank } from "./FmInstrumentBank.js";
import { FmNotes } from "./FmNotes.js";
import { FmSynthesizerVoice } from "./FmSynthesizerVoice.js";
import { GeneralMidi } from "../GeneralMidi.js";
import type { MidiEvent } from "../MidiEvent.js";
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
    /// The frequency of the key 0
    private static readonly FIRST_FREQUENCY = 8.1758;
    private static readonly KEYS_OF_OCTAVE = 12;
    /// The keys that the chips play: the other ones go up or down by octaves to them
    private static readonly FIRST_KEY = 12;
    private static readonly LAST_KEY = 107;

    private readonly voices: FmSynthesizerVoice[];
    private readonly notes: FmNotes;
    private readonly leftSide: number[];
    private readonly rightSide: number[];
    private sampleRate: number;
    private time: number;

    public constructor(inBank: FmInstrumentBank) {
        this.voices = [];
        for (let i = 0; i < FmSynthesizer.VOICES; i++) {
            this.voices[i] = new FmSynthesizerVoice();
        }
        this.notes = new FmNotes(inBank, this.voices);
        this.leftSide = new Array<number>(FmSynthesizer.BLOCK).fill(0);
        this.rightSide = new Array<number>(FmSynthesizer.BLOCK).fill(0);
        this.sampleRate = 44100.0;
        this.time = 0.0;
        this.reset(44100);
    }

    /**
    The frequency of a pitch, in semitones from the key 0
    */
    public static frequencyOf(pitch: number): number {
        return FmSynthesizer.FIRST_FREQUENCY * Math.pow(2.0, pitch / FmSynthesizer.KEYS_OF_OCTAVE);
    }

    /**
    The pitch, in semitones from the key 0, that a voice of an instrument gives to a key: the fixed key of the
    instrument or the one of the note, with the offset of the voice, in the octaves that the chips play, and with the
    detune of the second voice
    @param voice 0 for the first voice and 1 for the second one
    */
    public static pitchOf(instrument: FmInstrument, voice: number, key: number): number {
        let sounded =
            (instrument.hasFixedKey() ? instrument.getFixedKey() : key) + instrument.getVoice(voice).getKeyOffset();
        while (sounded < FmSynthesizer.FIRST_KEY) {
            sounded += FmSynthesizer.KEYS_OF_OCTAVE;
        }
        while (sounded > FmSynthesizer.LAST_KEY) {
            sounded -= FmSynthesizer.KEYS_OF_OCTAVE;
        }
        return sounded + (voice === 0 ? 0.0 : instrument.getDetune());
    }

    public reset(inSampleRate: number): void {
        this.sampleRate = inSampleRate;
        this.time = 0.0;
        for (let i = 0; i < FmSynthesizer.VOICES; i++) {
            this.voices[i]!.setSampleRate(inSampleRate);
        }
        this.notes.reset();
    }

    public setChannelAudible(channel: number, inAudible: boolean): void {
        this.notes.setChannelAudible(channel, inAudible);
    }

    public processEvent(event: MidiEvent): void {
        this.notes.processEvent(event);
    }

    /// BORROW: `samplesRef`: valid during the call
    public render(samplesRef: Int16Array, firstFrame: number, frames: number): void {
        for (let done = 0; done < frames; done += FmSynthesizer.BLOCK) {
            this.renderBlock(samplesRef, firstFrame + done, Math.min(FmSynthesizer.BLOCK, frames - done));
        }
    }

    /// BORROW: `samplesRef`: valid during the call
    private renderBlock(samplesRef: Int16Array, firstFrame: number, frames: number): void {
        for (let i = 0; i < frames; i++) {
            this.leftSide[i] = 0.0;
            this.rightSide[i] = 0.0;
        }
        const tremolo = 0.5 - 0.5 * Math.cos(2.0 * Math.PI * FmSynthesizer.TREMOLO_FREQUENCY * this.time);
        const vibrato = Math.sin(2.0 * Math.PI * FmSynthesizer.VIBRATO_FREQUENCY * this.time);
        for (let i = 0; i < FmSynthesizer.VOICES; i++) {
            const voice = this.voices[i]!;
            if (voice.isActive()) {
                // The same power at any place between both sides
                const angle = (0.5 * Math.PI * voice.getPan()) / GeneralMidi.LAST_VALUE;
                const gain = voice.isAudible() ? FmSynthesizer.VOICE_GAIN : 0.0;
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
            samplesRef[2 * (firstFrame + i)] = FmSynthesizer.toSample(this.leftSide[i]!);
            samplesRef[2 * (firstFrame + i) + 1] = FmSynthesizer.toSample(this.rightSide[i]!);
        }
        this.time += frames / this.sampleRate;
    }

    private static toSample(value: number): number {
        return Math.round(32767.0 * Math.max(-1.0, Math.min(1.0, value)));
    }
}
