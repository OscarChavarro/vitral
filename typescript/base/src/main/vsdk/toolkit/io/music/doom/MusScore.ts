import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { MidiSequence } from "../../../media/music/MidiSequence.js";
import type { MusHeader } from "./MusHeader.js";

/**
Port of `vsdk.toolkit.io.music.doom.MusScore`.

A music lump of the Doom engine (MUS) already converted to MIDI: its header,
its music as a `MidiSequence` of one track, and which event of that track is
each event of the lump, since the conversion adds some. Nothing above the
reader knows the events of MUS.
*/
export class MusScore {
    private readonly header: MusHeader;
    private readonly sequence: MidiSequence;
    private readonly eventIndexes: ArrayList<number>;

    public constructor(inHeader: MusHeader, inSequence: MidiSequence, inEventIndexes: ArrayList<number>) {
        this.header = inHeader;
        this.sequence = inSequence;
        this.eventIndexes = new ArrayList<number>(inEventIndexes);
    }

    public getHeader(): MusHeader {
        return this.header;
    }

    public getSequence(): MidiSequence {
        return this.sequence;
    }

    /**
    The events of the lump
    */
    public getEventCount(): number {
        return this.eventIndexes.size();
    }

    /**
    The event of the track of the sequence made from an event of the lump
    */
    public getMidiEventOf(event: number): number {
        return this.eventIndexes.get(event);
    }

    /**
    The event of the lump from which an event of the track was made, or -1
    for one that the conversion added
    */
    public findEventOf(midiEvent: number): number {
        // The indexes grow
        let first = 0;
        let last = this.eventIndexes.size() - 1;
        while (first <= last) {
            const middle = Math.trunc((first + last) / 2);
            const found = this.eventIndexes.get(middle);
            if (found === midiEvent) {
                return middle;
            }
            if (found < midiEvent) {
                first = middle + 1;
            } else {
                last = middle - 1;
            }
        }
        return -1;
    }
}
