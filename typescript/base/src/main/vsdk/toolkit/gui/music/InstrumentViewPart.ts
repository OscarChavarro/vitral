import type { InstrumentViewPartKind } from "./InstrumentViewPartKind.js";

/**
Port of `vsdk.toolkit.gui.music.InstrumentViewPart`.

A part of an `InstrumentView` that the pointer touches: one of its kinds, with the index of the instrument, of the tab
or of the key of the piano, or with the element that the diagram has there
*/
export class InstrumentViewPart {
    private readonly kind: InstrumentViewPartKind;
    private readonly index: number;

    private constructor(inKind: InstrumentViewPartKind, inIndex: number) {
        this.kind = inKind;
        this.index = inIndex;
    }

    public static of(kind: InstrumentViewPartKind, index: number): InstrumentViewPart {
        return new InstrumentViewPart(kind, index);
    }

    public getKind(): InstrumentViewPartKind {
        return this.kind;
    }

    /**
    The index of an INSTRUMENT, a TAB or a KEY, the element of a DIAGRAM, or -1
    */
    public getIndex(): number {
        return this.index;
    }

    public isSameAs(other: InstrumentViewPart): boolean {
        return this.kind === other.kind && this.index === other.index;
    }
}
