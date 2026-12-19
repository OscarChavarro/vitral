package vsdk.toolkit.gui.music;

/**
A part of an `InstrumentView` that the pointer touches: one of its kinds, with the index of the instrument, of the tab
or of the key of the piano, or with the element that the diagram has there
*/
public final class InstrumentViewPart
{
    private final InstrumentViewPartKind kind;
    private final int index;

    private InstrumentViewPart(InstrumentViewPartKind inKind, int inIndex)
    {
        kind = inKind;
        index = inIndex;
    }

    public static InstrumentViewPart of(InstrumentViewPartKind kind, int index)
    {
        return new InstrumentViewPart(kind, index);
    }

    public InstrumentViewPartKind getKind()
    {
        return kind;
    }

    /**
    The index of an INSTRUMENT, a TAB or a KEY, the element of a DIAGRAM, or -1
    */
    public int getIndex()
    {
        return index;
    }

    public boolean isSameAs(InstrumentViewPart other)
    {
        return kind == other.kind && index == other.index;
    }
}
