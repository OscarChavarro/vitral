/**
Port of `vsdk.toolkit.gui.music.InstrumentViewPartKind`.

The kinds of the parts of an `InstrumentView` that the pointer touches (`InstrumentViewPart`)
*/
export enum InstrumentViewPartKind {
    NONE,
    // The bar of the instrument
    PROGRAMS,
    PERCUSSIONS,
    PREVIOUS,
    NEXT,
    TAB,
    // The list of instruments
    INSTRUMENT,
    LIST_SCROLL,
    // The diagram: what it shows of the instrument
    DIAGRAM,
    // The bar of the piano, the wave and the piano
    OCTAVE_DOWN,
    OCTAVE_UP,
    WAVE,
    KEY,
}
