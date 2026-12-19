import { FmInstrumentPart } from "../../../media/music/synthesis/FmInstrumentPart.js";
import type { FmInstrumentViewPartKind } from "./FmInstrumentViewPartKind.js";

/**
Port of `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentViewPart`.

A part of an `FmInstrumentView` that the pointer touches: one of its kinds, with the index of the instrument, of the
voice or of the key of the piano, or with what the diagram shows there
*/
export class FmInstrumentViewPart {
    private readonly kind: FmInstrumentViewPartKind;
    private readonly index: number;
    private readonly element: FmInstrumentPart;

    public constructor(inKind: FmInstrumentViewPartKind, inIndex: number, inElement: FmInstrumentPart) {
        this.kind = inKind;
        this.index = inIndex;
        this.element = inElement;
    }

    public static of(kind: FmInstrumentViewPartKind, index: number): FmInstrumentViewPart {
        return new FmInstrumentViewPart(kind, index, FmInstrumentPart.ofInstrument());
    }

    public getKind(): FmInstrumentViewPartKind {
        return this.kind;
    }

    /**
    The index of an INSTRUMENT, a VOICE or a KEY, or -1
    */
    public getIndex(): number {
        return this.index;
    }

    /**
    What a part of DIAGRAM is of the instrument
    */
    public getElement(): FmInstrumentPart {
        return this.element;
    }

    public isSameAs(other: FmInstrumentViewPart): boolean {
        return this.kind === other.kind && this.index === other.index && this.element.isSameAs(other.element);
    }
}
