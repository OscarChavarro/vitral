import type { PianoRollPartKind } from "./PianoRollPartKind.js";

/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRollPart`.

A part of a `PianoRoll` that the pointer touches: one of its kinds, and for the
parts of a track, a note or a marker the index of the track and of the element
in it
*/
export class PianoRollPart {
    private readonly kind: PianoRollPartKind;
    private readonly track: number;
    private readonly element: number;

    public constructor(inKind: PianoRollPartKind, inTrack: number, inElement: number) {
        this.kind = inKind;
        this.track = inTrack;
        this.element = inElement;
    }

    public getKind(): PianoRollPartKind {
        return this.kind;
    }

    /**
    The index of the track, or -1
    */
    public getTrack(): number {
        return this.track;
    }

    /**
    The index of the note or of the marker in its track, or -1
    */
    public getElement(): number {
        return this.element;
    }

    public isSameAs(other: PianoRollPart): boolean {
        return this.kind === other.kind && this.track === other.track && this.element === other.element;
    }
}
