package vsdk.toolkit.gui.viewer.md2;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** A text of the HUD of an MD2 viewer attached to a vertex of the selection. */
public final class Md2ViewerCornerLabel
{
    private final Vector3Dd position;
    private final String text;
    private final boolean emphasized;

    public Md2ViewerCornerLabel(Vector3Dd position, String text,
        boolean emphasized)
    {
        this.position = position;
        this.text = text;
        this.emphasized = emphasized;
    }

    /** The vertex, in the pose being shown. */
    public Vector3Dd getPosition()
    {
        return position;
    }

    public String getText()
    {
        return text;
    }

    /** True for the corner the path names, drawn in red. */
    public boolean isEmphasized()
    {
        return emphasized;
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
