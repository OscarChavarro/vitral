package vsdk.toolkit.gui.music.fmsynthesis;

/**
The kinds of the parts of an `FmInstrumentView` that the pointer touches (`FmInstrumentViewPart`)
*/
public enum FmInstrumentViewPartKind
{
    NONE,
    // The bar of the instrument
    PROGRAMS,
    PERCUSSIONS,
    PREVIOUS,
    NEXT,
    VOICE,
    // The list of instruments
    INSTRUMENT,
    LIST_SCROLL,
    // The diagram: what it shows of the instrument
    DIAGRAM,
    // The bar of the piano, the wave and the piano
    OCTAVE_DOWN,
    OCTAVE_UP,
    WAVE,
    KEY
}
