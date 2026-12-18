import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { FmInstrument } from "./FmInstrument.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmInstrumentBank`.

The instruments of an `FmSynthesizer`: one for each program, and one for each
key of the percussion from a first one on
*/
export class FmInstrumentBank {
    private readonly programs: ArrayList<FmInstrument>;
    private readonly percussions: ArrayList<FmInstrument>;
    private readonly firstPercussionKey: number;

    public constructor(
        inPrograms: ArrayList<FmInstrument>,
        inPercussions: ArrayList<FmInstrument>,
        inFirstPercussionKey: number,
    ) {
        this.programs = new ArrayList<FmInstrument>(inPrograms);
        this.percussions = new ArrayList<FmInstrument>(inPercussions);
        this.firstPercussionKey = inFirstPercussionKey;
    }

    public getProgramCount(): number {
        return this.programs.size();
    }

    public getProgram(program: number): FmInstrument {
        return this.programs.get(program);
    }

    public getPercussionCount(): number {
        return this.percussions.size();
    }

    public hasPercussion(key: number): boolean {
        return key >= this.firstPercussionKey && key < this.firstPercussionKey + this.percussions.size();
    }

    public getFirstPercussionKey(): number {
        return this.firstPercussionKey;
    }

    public getPercussion(key: number): FmInstrument {
        return this.percussions.get(key - this.firstPercussionKey);
    }
}
