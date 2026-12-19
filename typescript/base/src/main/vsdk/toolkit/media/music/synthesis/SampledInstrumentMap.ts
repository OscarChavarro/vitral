import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { GeneralMidi } from "../GeneralMidi.js";
import { MidiEventCommand } from "../MidiEventCommand.js";
import type { MidiSequence } from "../MidiSequence.js";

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
        for (let i = 0; i < this.programFiles.length; i++) {
            this.programFiles[i] = "";
        }
        for (let i = 0; i < this.percussionFiles.length; i++) {
            this.percussionFiles[i] = "";
        }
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

    /**
    Every file of the map, once
    */
    public getFiles(): ArrayList<string> {
        const files = new ArrayList<string>();
        for (let i = 0; i < GeneralMidi.PROGRAMS; i++) {
            SampledInstrumentMap.addOnce(files, this.programFiles[i]!);
        }
        for (let i = 0; i < GeneralMidi.KEYS; i++) {
            SampledInstrumentMap.addOnce(files, this.percussionFiles[i]!);
        }
        return files;
    }

    /**
    The files of the instruments that a music plays, once
    */
    public getFilesOf(sequence: MidiSequence): ArrayList<string> {
        const files = new ArrayList<string>();
        const events = sequence.getEventsInOrder();
        const programs = new Array<number>(GeneralMidi.CHANNELS).fill(0);
        for (let i = 0; i < events.size(); i++) {
            const event = events.get(i);
            if (!event.isOfChannel()) {
                continue;
            }
            const channel = event.getChannel();
            if (event.getCommand() === MidiEventCommand.PROGRAM_CHANGE) {
                programs[channel] = event.getData(0);
            } else if (event.isKeyPress()) {
                SampledInstrumentMap.addOnce(
                    files,
                    channel === GeneralMidi.PERCUSSION_CHANNEL
                        ? this.percussionFiles[event.getData(0)]!
                        : this.programFiles[programs[channel]!]!,
                );
            }
        }
        return files;
    }

    private static addOnce(files: ArrayList<string>, file: string): void {
        if (file !== "" && !files.contains(file)) {
            files.add(file);
        }
    }
}
