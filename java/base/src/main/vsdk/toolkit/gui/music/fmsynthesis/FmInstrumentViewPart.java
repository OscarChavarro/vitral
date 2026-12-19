package vsdk.toolkit.gui.music.fmsynthesis;

import vsdk.toolkit.media.music.synthesis.FmInstrumentPart;

/**
A part of an `FmInstrumentView` that the pointer touches: one of its kinds, with the index of the instrument, of the
voice or of the key of the piano, or with what the diagram shows there
*/
public final class FmInstrumentViewPart
{
    private final FmInstrumentViewPartKind kind;
    private final int index;
    private final FmInstrumentPart element;

    public FmInstrumentViewPart(FmInstrumentViewPartKind inKind, int inIndex, FmInstrumentPart inElement)
    {
        kind = inKind;
        index = inIndex;
        element = inElement;
    }

    public static FmInstrumentViewPart of(FmInstrumentViewPartKind kind, int index)
    {
        return new FmInstrumentViewPart(kind, index, FmInstrumentPart.ofInstrument());
    }

    public FmInstrumentViewPartKind getKind()
    {
        return kind;
    }

    /**
    The index of an INSTRUMENT, a VOICE or a KEY, or -1
    */
    public int getIndex()
    {
        return index;
    }

    /**
    What a part of DIAGRAM is of the instrument
    */
    public FmInstrumentPart getElement()
    {
        return element;
    }

    public boolean isSameAs(FmInstrumentViewPart other)
    {
        return kind == other.kind && index == other.index && element.isSameAs(other.element);
    }
}
