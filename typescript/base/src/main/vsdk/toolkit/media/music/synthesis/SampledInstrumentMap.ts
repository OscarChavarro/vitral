import { GeneralMidi } from "../GeneralMidi.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.SampledInstrumentMap`.

Which file of samples plays each instrument of General MIDI, for a synthesizer
of sampled instruments: the patches of the Gravis UltraSound, or the ones of
Timidity, whose configuration says the same. The names have no extension, and
an empty one is an instrument without a file.
*/
export class SampledInstrumentMap {
    private readonly programFiles: string[];
    private readonly percussionFiles: string[];

    /**
    A map without any file
    */
    public constructor() {
        this.programFiles = new Array<string>(GeneralMidi.PROGRAMS).fill("");
        this.percussionFiles = new Array<string>(GeneralMidi.KEYS).fill("");
    }

    public getProgramFile(program: number): string {
        return this.programFiles[program]!;
    }

    public setProgramFile(program: number, file: string): void {
        this.programFiles[program] = file;
    }

    /**
    The file of a key of the percussion channel
    */
    public getPercussionFile(key: number): string {
        return this.percussionFiles[key]!;
    }

    public setPercussionFile(key: number, file: string): void {
        this.percussionFiles[key] = file;
    }
}
