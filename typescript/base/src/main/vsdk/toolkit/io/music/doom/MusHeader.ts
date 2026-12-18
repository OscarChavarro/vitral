import { ArrayList } from "../../../../../java/util/ArrayList.js";

/**
Port of `vsdk.toolkit.io.music.doom.MusHeader`.

The header of a music lump of the Doom engine (MUS): where its score is in
the lump, how many channels it uses, and the instruments that it plays, so
that a program loads only those. An instrument is a program of General MIDI,
from 0 to 127, or 100 plus the key of a percussion one (135 to 181).
*/
export class MusHeader {
    /// What is added to the key of a percussion instrument
    public static readonly PERCUSSION_OFFSET = 100;
    public static readonly FIRST_PERCUSSION_INSTRUMENT = 128;
    private readonly scoreLength: number;
    private readonly scoreStart: number;
    private readonly primaryChannels: number;
    private readonly secondaryChannels: number;
    private readonly instruments: ArrayList<number>;

    public constructor(
        inScoreLength: number,
        inScoreStart: number,
        inPrimaryChannels: number,
        inSecondaryChannels: number,
        inInstruments: ArrayList<number>,
    ) {
        this.scoreLength = inScoreLength;
        this.scoreStart = inScoreStart;
        this.primaryChannels = inPrimaryChannels;
        this.secondaryChannels = inSecondaryChannels;
        this.instruments = new ArrayList<number>(inInstruments);
    }

    /**
    The bytes of the score
    */
    public getScoreLength(): number {
        return this.scoreLength;
    }

    /**
    The byte of the lump where the score starts
    */
    public getScoreStart(): number {
        return this.scoreStart;
    }

    /**
    The channels used from 0 on, without the percussion one
    */
    public getPrimaryChannels(): number {
        return this.primaryChannels;
    }

    /**
    The channels used from 10 on
    */
    public getSecondaryChannels(): number {
        return this.secondaryChannels;
    }

    public getInstrumentCount(): number {
        return this.instruments.size();
    }

    public getInstrument(index: number): number {
        return this.instruments.get(index);
    }
}
