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
    private readonly instruments: ArrayList<SampledInstrument>;
    private readonly programs: (SampledInstrument | null)[];
    private readonly percussions: (SampledInstrument | null)[];

    /**
    Without any instrument yet
    */
    public constructor(inMap: SampledInstrumentMap) {
        this.map = inMap;
        this.files = new ArrayList<string>();
        this.instruments = new ArrayList<SampledInstrument>();
        this.programs = new Array<SampledInstrument | null>(GeneralMidi.PROGRAMS).fill(null);
        this.percussions = new Array<SampledInstrument | null>(GeneralMidi.KEYS).fill(null);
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
    public addInstrument(file: string, instrument: SampledInstrument): void {
        this.files.add(file);
        this.instruments.add(instrument);
        for (let i = 0; i < GeneralMidi.PROGRAMS; i++) {
            if (this.map.getProgramFile(i) === file) {
                this.programs[i] = instrument;
            }
        }
        for (let i = 0; i < GeneralMidi.KEYS; i++) {
            if (this.map.getPercussionFile(i) === file) {
                this.percussions[i] = instrument;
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
    public getProgram(program: number): SampledInstrument | null {
        return this.programs[program]!;
    }

    /**
    The instrument of a key of the percussion channel, or null
    */
    public getPercussion(key: number): SampledInstrument | null {
        return this.percussions[key]!;
    }
}
