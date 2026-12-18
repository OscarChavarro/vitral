import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { MidiEvent } from "./MidiEvent.js";
import type { MidiTrack } from "./MidiTrack.js";

/**
Port of `vsdk.toolkit.media.music.MidiSequence`.

The music of a Standard MIDI File, whatever the format it was read from: its
format (0: one track; 1: tracks played together; 2: sequences played one by
one), its division (the ticks of a quarter note, or SMPTE frames and ticks
when its high bit is set), and its tracks of events.

`MidiTempoMap` gives the seconds of its ticks, `MidiNote` its notes, and
`MidiPlayer` plays it.
*/
export class MidiSequence {
    public static readonly ONE_TRACK = 0;
    public static readonly SIMULTANEOUS_TRACKS = 1;
    public static readonly SEQUENTIAL_TRACKS = 2;
    private readonly format: number;
    private readonly division: number;
    private readonly tracks: ArrayList<MidiTrack>;

    public constructor(inFormat: number, inDivision: number, inTracks: ArrayList<MidiTrack>) {
        this.format = inFormat;
        this.division = inDivision;
        this.tracks = new ArrayList<MidiTrack>(inTracks);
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

    public getTrack(track: number): MidiTrack {
        return this.tracks.get(track);
    }

    /**
    The tick where the last track ends
    */
    public getLastTick(): number {
        let last = 0;
        for (let i = 0; i < this.tracks.size(); i++) {
            last = Math.max(last, this.tracks.get(i).getLastTick());
        }
        return last;
    }

    /**
    Every event of the tracks in the order in which they are played: by their
    ticks, and at the same tick the ones of the first tracks before
    */
    public getEventsInOrder(): ArrayList<MidiEvent> {
        const next: number[] = new Array<number>(this.tracks.size()).fill(0);
        const ordered = new ArrayList<MidiEvent>();
        for (;;) {
            let first = -1;
            for (let i = 0; i < this.tracks.size(); i++) {
                if (
                    next[i]! < this.tracks.get(i).getEventCount() &&
                    (first < 0 || this.eventAt(i, next).getTick() < this.eventAt(first, next).getTick())
                ) {
                    first = i;
                }
            }
            if (first < 0) {
                return ordered;
            }
            ordered.add(this.eventAt(first, next));
            next[first]!++;
        }
    }

    private eventAt(track: number, next: number[]): MidiEvent {
        return this.tracks.get(track).getEvent(next[track]!);
    }
}
