import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { FmEnvelope } from "@vitral/base/vsdk/toolkit/media/music/synthesis/FmEnvelope";
import { FmInstrument } from "@vitral/base/vsdk/toolkit/media/music/synthesis/FmInstrument";
import { FmInstrumentBank } from "@vitral/base/vsdk/toolkit/media/music/synthesis/FmInstrumentBank";
import { FmOperator } from "@vitral/base/vsdk/toolkit/media/music/synthesis/FmOperator";
import { FmVoice } from "@vitral/base/vsdk/toolkit/media/music/synthesis/FmVoice";
import type { FmWaveform } from "@vitral/base/vsdk/toolkit/media/music/synthesis/FmWaveform";

/** The name of the processor of `MidiWorkletProcessor`. */
export const MIDI_WORKLET_PROCESSOR = "vitral-midi";

export interface MidiWorkletOperator {
    readonly attackRate: number;
    readonly decayRate: number;
    readonly sustainLevel: number;
    readonly releaseRate: number;
    readonly held: boolean;
    readonly scaledByPitch: boolean;
    readonly waveform: FmWaveform;
    readonly frequencyFactor: number;
    readonly level: number;
    readonly levelScaling: number;
    readonly tremolo: boolean;
    readonly vibrato: boolean;
}

export interface MidiWorkletVoice {
    readonly modulator: MidiWorkletOperator;
    readonly carrier: MidiWorkletOperator;
    readonly feedback: number;
    readonly additive: boolean;
    readonly keyOffset: number;
}

export interface MidiWorkletInstrument {
    readonly name: string;
    readonly fixedKey: number;
    readonly firstVoice: MidiWorkletVoice;
    readonly secondVoice: MidiWorkletVoice;
    readonly doubleVoice: boolean;
    readonly detune: number;
}

/** An `FmInstrumentBank` as plain data: the messages between threads do not keep the classes. */
export interface MidiWorkletBank {
    readonly programs: readonly MidiWorkletInstrument[];
    readonly percussions: readonly MidiWorkletInstrument[];
    readonly firstPercussionKey: number;
}

/** A change of the mixer of a channel. */
export type MidiWorkletMixerOrder =
    | { readonly kind: "volume" | "pan"; readonly channel: number; readonly value: number }
    | { readonly kind: "audible"; readonly channel: number; readonly audible: boolean };

/** What the page asks the processor for. */
export type MidiWorkletOrder =
    | MidiWorkletMixerOrder
    | { readonly kind: "play"; readonly second: number; readonly play: number }
    | { readonly kind: "stop" };

/** What the processor is made with. */
export interface MidiWorkletOptions {
    /** The sequence as a standard MIDI file */
    readonly sequence: Uint8Array;
    readonly bank: MidiWorkletBank;
}

/** The processor gives the first frame of a play at a time of the `AudioContext`. */
export interface MidiWorkletStart {
    /** The number of the play order */
    readonly play: number;
    readonly time: number;
}

/** The name of the processor of `MidiLiveWorkletProcessor`. */
export const MIDI_LIVE_WORKLET_PROCESSOR = "vitral-midi-live";

/** What the processor of the notes of the moment is made with. */
export interface MidiLiveWorkletOptions {
    readonly bank: MidiWorkletBank;
}

/** A message of a channel for now, or the end of the processor. */
export type MidiLiveWorkletOrder =
    | {
          readonly kind: "event";
          /** The number of the command: a command is an object, which would be another one in the other thread */
          readonly status: number;
          readonly channel: number;
          readonly first: number;
          readonly second: number;
      }
    | { readonly kind: "stop" };

/** The last samples that the processor made, both sides joined. */
export interface MidiLiveWorkletWave {
    readonly sampleRate: number;
    readonly samples: Float32Array;
}

/** The instruments of an `FmInstrumentBank` as plain data, and back. */
export class MidiWorkletBanks {
    private constructor() {}

    public static toMessage(bank: FmInstrumentBank): MidiWorkletBank {
        const firstPercussionKey = bank.getFirstPercussionKey();
        const programs: MidiWorkletInstrument[] = [];
        for (let i = 0; i < bank.getProgramCount(); i++) {
            programs.push(MidiWorkletBanks.toInstrumentMessage(bank.getProgram(i)));
        }
        const percussions: MidiWorkletInstrument[] = [];
        for (let i = 0; i < bank.getPercussionCount(); i++) {
            percussions.push(MidiWorkletBanks.toInstrumentMessage(bank.getPercussion(firstPercussionKey + i)));
        }
        return { programs, percussions, firstPercussionKey };
    }

    public static ofMessage(message: MidiWorkletBank): FmInstrumentBank {
        const programs = new ArrayList<FmInstrument>();
        message.programs.forEach((instrument) => programs.add(MidiWorkletBanks.ofInstrumentMessage(instrument)));
        const percussions = new ArrayList<FmInstrument>();
        message.percussions.forEach((instrument) => percussions.add(MidiWorkletBanks.ofInstrumentMessage(instrument)));
        return new FmInstrumentBank(programs, percussions, message.firstPercussionKey);
    }

    private static toInstrumentMessage(instrument: FmInstrument): MidiWorkletInstrument {
        return {
            name: instrument.getName(),
            fixedKey: instrument.getFixedKey(),
            firstVoice: MidiWorkletBanks.toVoiceMessage(instrument.getFirstVoice()),
            secondVoice: MidiWorkletBanks.toVoiceMessage(instrument.getSecondVoice()),
            doubleVoice: instrument.isDoubleVoice(),
            detune: instrument.getDetune(),
        };
    }

    private static ofInstrumentMessage(message: MidiWorkletInstrument): FmInstrument {
        return new FmInstrument(
            message.name,
            message.fixedKey,
            MidiWorkletBanks.ofVoiceMessage(message.firstVoice),
            MidiWorkletBanks.ofVoiceMessage(message.secondVoice),
            message.doubleVoice,
            message.detune,
        );
    }

    private static toVoiceMessage(voice: FmVoice): MidiWorkletVoice {
        return {
            modulator: MidiWorkletBanks.toOperatorMessage(voice.getModulator()),
            carrier: MidiWorkletBanks.toOperatorMessage(voice.getCarrier()),
            feedback: voice.getFeedback(),
            additive: voice.isAdditive(),
            keyOffset: voice.getKeyOffset(),
        };
    }

    private static ofVoiceMessage(message: MidiWorkletVoice): FmVoice {
        return new FmVoice(
            MidiWorkletBanks.ofOperatorMessage(message.modulator),
            MidiWorkletBanks.ofOperatorMessage(message.carrier),
            message.feedback,
            message.additive,
            message.keyOffset,
        );
    }

    private static toOperatorMessage(operator: FmOperator): MidiWorkletOperator {
        const envelope = operator.getEnvelope();
        return {
            attackRate: envelope.getAttackRate(),
            decayRate: envelope.getDecayRate(),
            sustainLevel: envelope.getSustainLevel(),
            releaseRate: envelope.getReleaseRate(),
            held: envelope.isHeld(),
            scaledByPitch: envelope.isScaledByPitch(),
            waveform: operator.getWaveform(),
            frequencyFactor: operator.getFrequencyFactor(),
            level: operator.getLevel(),
            levelScaling: operator.getLevelScaling(),
            tremolo: operator.hasTremolo(),
            vibrato: operator.hasVibrato(),
        };
    }

    private static ofOperatorMessage(message: MidiWorkletOperator): FmOperator {
        return new FmOperator(
            new FmEnvelope(
                message.attackRate,
                message.decayRate,
                message.sustainLevel,
                message.releaseRate,
                message.held,
                message.scaledByPitch,
            ),
            message.waveform,
            message.frequencyFactor,
            message.level,
            message.levelScaling,
            message.tremolo,
            message.vibrato,
        );
    }
}
