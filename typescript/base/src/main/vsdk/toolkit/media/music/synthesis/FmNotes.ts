import type { FmInstrument } from "./FmInstrument.js";
import type { FmInstrumentBank } from "./FmInstrumentBank.js";
import type { FmPlayedVoice } from "./FmPlayedVoice.js";
import { FmSynthesizer } from "./FmSynthesizer.js";
import { GeneralMidi } from "../GeneralMidi.js";
import { MidiNotes } from "./MidiNotes.js";
import type { PlayedVoice } from "./PlayedVoice.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmNotes`.

Plays the messages of the 16 channels of MIDI with the voices of a synthesizer of FM and the instruments of an
`FmInstrumentBank`: one or two voices for each note, and the percussion of the channel 10.

How a voice sounds is of each synthesizer.
*/
export class FmNotes extends MidiNotes {
    private readonly bank: FmInstrumentBank;
    private readonly voices: FmPlayedVoice[];

    /**
    @param inVoices the ones of the synthesizer, which keeps them too
    */
    public constructor(inBank: FmInstrumentBank, inVoices: FmPlayedVoice[]) {
        super(inVoices.length);
        this.bank = inBank;
        this.voices = inVoices;
    }

    protected override getPlayedVoice(index: number): PlayedVoice {
        return this.voices[index]!;
    }

    protected override startNote(channel: number, key: number, velocity: number): void {
        const percussion = channel === GeneralMidi.PERCUSSION_CHANNEL;
        if (percussion && !this.bank.hasPercussion(key)) {
            return;
        }
        const instrument = percussion ? this.bank.getPercussion(key) : this.bank.getProgram(this.getProgram(channel));
        this.startVoice(instrument, 0, channel, key, velocity);
        if (instrument.isDoubleVoice()) {
            this.startVoice(instrument, 1, channel, key, velocity);
        }
    }

    private startVoice(instrument: FmInstrument, index: number, channel: number, key: number, velocity: number): void {
        const place = this.takeVoice(channel, key, velocity, index > 0);
        if (place === MidiNotes.NO_VOICE) {
            return;
        }
        this.voices[place]!.start(
            instrument.getVoice(index),
            FmSynthesizer.pitchOf(instrument, index, key),
            this.getBend(channel),
        );
        this.settleVoice(place);
    }
}
