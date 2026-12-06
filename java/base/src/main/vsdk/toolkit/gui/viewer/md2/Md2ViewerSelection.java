package vsdk.toolkit.gui.viewer.md2;

/**
An element of an MD2 model selected in the host of an MD2 viewer: a
triangle of the triangle list, or an OpenGL command (a strip or a fan), with
an optional corner of a triangle to emphasize. It is immutable.
*/
public final class Md2ViewerSelection
{
    private final Md2ViewerSelectionKind kind;
    private final int index;
    private final int corner;
    private final String elementName;
    private final String type;

    /**
    @param kind what the selection points at
    @param index the index of the triangle, or of the OpenGL command in the
    order of the file
    @param corner the corner of the triangle to emphasize (0 to 2), or -1
    @param elementName the path the host gave
    @param type the type the host gave
    */
    public Md2ViewerSelection(Md2ViewerSelectionKind kind, int index,
        int corner, String elementName, String type)
    {
        this.kind = kind;
        this.index = index;
        this.corner = corner;
        this.elementName = elementName;
        this.type = type;
    }

    public Md2ViewerSelectionKind getKind()
    {
        return kind;
    }

    public int getIndex()
    {
        return index;
    }

    public int getCorner()
    {
        return corner;
    }

    public String getElementName()
    {
        return elementName;
    }

    public String getType()
    {
        return type;
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
