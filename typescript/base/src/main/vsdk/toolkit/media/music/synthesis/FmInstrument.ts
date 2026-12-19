import type { FmVoice } from "./FmVoice.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmInstrument`.

An instrument of an `FmInstrumentBank`: one or two voices that play each note,
and its name. It is what the cards with a chip of FM synthesis (the OPL family:
Adlib, Sound Blaster...) played in the games of their time; each game keeps its
instruments in a format of its own, which its reader turns into this.
*/
export class FmInstrument {
    /// The fixed key of the instruments that play the key of the note
    public static readonly NO_FIXED_KEY = -1;
    private readonly name: string;
    private readonly fixedKey: number;
    private readonly firstVoice: FmVoice;
    private readonly secondVoice: FmVoice;
    private readonly doubleVoice: boolean;
    private readonly detune: number;

    /**
    @param inFixedKey the key that it plays whatever the one of the note is, as the percussion, or NO_FIXED_KEY
    @param inDoubleVoice whether the second voice plays too
    @param inDetune the semitones from the first voice to the second one, a part of one to make the sound thicker
    */
    public constructor(
        inName: string,
        inFixedKey: number,
        inFirstVoice: FmVoice,
        inSecondVoice: FmVoice,
        inDoubleVoice: boolean,
        inDetune: number,
    ) {
        this.name = inName;
        this.fixedKey = inFixedKey;
        this.firstVoice = inFirstVoice;
        this.secondVoice = inSecondVoice;
        this.doubleVoice = inDoubleVoice;
        this.detune = inDetune;
    }

    public getName(): string {
        return this.name;
    }

    public hasFixedKey(): boolean {
        return this.fixedKey !== FmInstrument.NO_FIXED_KEY;
    }

    public getFixedKey(): number {
        return this.fixedKey;
    }

    public getFirstVoice(): FmVoice {
        return this.firstVoice;
    }

    public getSecondVoice(): FmVoice {
        return this.secondVoice;
    }

    /**
    @param index 0 for the first voice and 1 for the second one
    */
    public getVoice(index: number): FmVoice {
        return index === 0 ? this.firstVoice : this.secondVoice;
    }

    public isDoubleVoice(): boolean {
        return this.doubleVoice;
    }

    public getDetune(): number {
        return this.detune;
    }
}
