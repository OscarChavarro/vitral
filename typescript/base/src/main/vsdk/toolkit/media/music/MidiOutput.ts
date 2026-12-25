import type { MidiEngine } from "./MidiEngine.js";
import type { MidiSequence } from "./MidiSequence.js";

/**
Port of `vsdk.toolkit.media.music.MidiOutput`.

One of the ways of hearing a music, with a name for the user
*/
export interface MidiOutput {
    getName(): string;

    /**
    What plays a sequence in this output, silent yet
    */
    /// OWN (return): new object; the caller owns it
    createEngine(sequence: MidiSequence): MidiEngine;
}
