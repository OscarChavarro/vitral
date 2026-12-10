import { ArrayList } from "../../../../java/util/ArrayList.js";

/**
The music of a Standard MIDI File: its format (0: one track; 1: tracks
played together; 2: sequences played one by one), its division (the ticks
of a quarter note, or SMPTE frames and ticks when its high bit is set), and
its tracks: the data of each MTrk chunk, delta times and events, without
the header of the chunk.
*/
export class MidiSequence {
    public static readonly ONE_TRACK = 0;
    public static readonly SIMULTANEOUS_TRACKS = 1;
    public static readonly SEQUENTIAL_TRACKS = 2;

    private readonly format: number;
    private readonly division: number;
    private readonly tracks: ArrayList<ArrayList<number>>;

    public constructor(inFormat: number, inDivision: number, inTracks: ArrayList<ArrayList<number>>) {
        this.format = inFormat;
        this.division = inDivision;
        this.tracks = new ArrayList<ArrayList<number>>();
        for (const track of inTracks) {
            this.tracks.add(new ArrayList<number>(track));
        }
    }

    public getFormat(): number {
        return this.format;
    }

    public getDivision(): number {
        return this.division;
    }

    public getTrackCount(): number {
        return this.tracks.size();
    }

    public getTrack(track: number): ArrayList<number> {
        return this.tracks.get(track);
    }
}
