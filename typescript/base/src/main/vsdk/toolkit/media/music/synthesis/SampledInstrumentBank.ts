import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { GeneralMidi } from "../GeneralMidi.js";
import type { SampledInstrument } from "./SampledInstrument.js";
import type { SampledInstrumentMap } from "./SampledInstrumentMap.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.SampledInstrumentBank`.

The instruments of a synthesizer of samples: the ones that the files of a `SampledInstrumentMap` have. Several programs
may share a file, and so an instrument; the files are given one by one, and a program is silent until its file is there,
so that a music may have only the ones that it plays (`SampledInstrumentMap.getFilesOf`).
*/
export class SampledInstrumentBank {
    private readonly map: SampledInstrumentMap;
    private readonly files: ArrayList<string>;
    /// OWN: elements are part of this object; released with it
    private readonly instruments: ArrayList<SampledInstrument>;
    /// ARENA: elements of the list `instruments` of this bank, or null; released with the bank
    private readonly programsRef: (SampledInstrument | null)[];
    /// ARENA: elements of the list `instruments` of this bank, or null; released with the bank
    private readonly percussionsRef: (SampledInstrument | null)[];

    /**
    Without any instrument yet
    */
    public constructor(inMap: SampledInstrumentMap) {
        this.map = inMap;
        this.files = new ArrayList<string>();
        this.instruments = new ArrayList<SampledInstrument>();
        this.programsRef = new Array<SampledInstrument | null>(GeneralMidi.PROGRAMS).fill(null);
        this.percussionsRef = new Array<SampledInstrument | null>(GeneralMidi.KEYS).fill(null);
    }

    public getMap(): SampledInstrumentMap {
        return this.map;
    }

    public hasFile(file: string): boolean {
        for (let i = 0; i < this.files.size(); i++) {
            if (this.files.get(i) === file) {
                return true;
            }
        }
        return false;
    }

    /**
    The instrument of a file of the map, which had none
    */
    /// OWN: `instrument`: ownership passes to this bank; released with it
    public addInstrument(file: string, instrument: SampledInstrument): void {
        this.files.add(file);
        this.instruments.add(instrument);
        for (let i = 0; i < GeneralMidi.PROGRAMS; i++) {
            if (this.map.getProgramFile(i) === file) {
                this.programsRef[i] = instrument;
            }
        }
        for (let i = 0; i < GeneralMidi.KEYS; i++) {
            if (this.map.getPercussionFile(i) === file) {
                this.percussionsRef[i] = instrument;
            }
        }
    }

    public getInstrumentCount(): number {
        return this.instruments.size();
    }

    /**
    The file of an instrument, in the order in which they were added
    */
    public getFile(index: number): string {
        return this.files.get(index);
    }

    public getInstrument(index: number): SampledInstrument {
        return this.instruments.get(index);
    }

    /**
    The instrument of a program, or null
    */
    /// BORROW (return): instrument owned by this bank, or null; valid while the bank lives
    public getProgram(program: number): SampledInstrument | null {
        return this.programsRef[program]!;
    }

    /**
    The instrument of a key of the percussion channel, or null
    */
    /// BORROW (return): instrument owned by this bank, or null; valid while the bank lives
    public getPercussion(key: number): SampledInstrument | null {
        return this.percussionsRef[key]!;
    }
}
