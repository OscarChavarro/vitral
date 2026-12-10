import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DmxInstrument } from "./DmxInstrument.js";

/**
The instruments of the OPL music of DMX (the GENMIDI lump): the 128 of the General MIDI programs, then the 47
percussion instruments of the notes 35 to 81 of the MIDI channel 10
*/
export class DmxInstrumentBank {
    public static readonly PROGRAMS = 128;
    public static readonly PERCUSSIONS = 47;
    /// The note of the first percussion instrument
    public static readonly FIRST_PERCUSSION_NOTE = 35;

    private readonly instruments: ArrayList<DmxInstrument>;

    /**
    instruments has the PROGRAMS instruments, then the PERCUSSIONS ones
    */
    public constructor(inInstruments: ArrayList<DmxInstrument>) {
        this.instruments = new ArrayList<DmxInstrument>(inInstruments);
    }

    public getCount(): number {
        return this.instruments.size();
    }

    public getInstrument(index: number): DmxInstrument {
        return this.instruments.get(index);
    }

    /**
    The instrument of a General MIDI program, from 0 to PROGRAMS - 1
    */
    public getProgram(program: number): DmxInstrument {
        return this.instruments.get(program);
    }

    /**
    Whether a note of the channel 10 has an instrument
    */
    public hasPercussion(note: number): boolean {
        return (
            note >= DmxInstrumentBank.FIRST_PERCUSSION_NOTE &&
            note < DmxInstrumentBank.FIRST_PERCUSSION_NOTE + DmxInstrumentBank.PERCUSSIONS
        );
    }

    /**
    The instrument of a note of the channel 10 that hasPercussion
    */
    public getPercussion(note: number): DmxInstrument {
        return this.instruments.get(DmxInstrumentBank.PROGRAMS + note - DmxInstrumentBank.FIRST_PERCUSSION_NOTE);
    }
}
