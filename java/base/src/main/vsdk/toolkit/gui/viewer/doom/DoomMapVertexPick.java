package vsdk.toolkit.gui.viewer.doom;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A vertex of the 3D model of a map of the Doom engine that the user picked in a view of the map (DoomMapVertexPicker): its
kind, its index among the vertices of the map (-1 when only the model has it) and where it is.
*/
public class DoomMapVertexPick
{
    /// A vertex of the VERTEXES lump of the map
    public static final int MAP_VERTEX = 0;
    /// A corner of the polygon of a leaf of the BSP
    public static final int BSP_VERTEX = 1;
    /// An end of a piece of a texture with holes
    public static final int TEXTURE_VERTEX = 2;

    private final int kind;
    private final int vertex;
    private final Vector3Dd position;

    public DoomMapVertexPick(int inKind, int inVertex, Vector3Dd inPosition)
    {
        kind = inKind;
        vertex = inVertex;
        position = inPosition;
    }

    public int getKind()
    {
        return kind;
    }

    public int getVertex()
    {
        return vertex;
    }

    public Vector3Dd getPosition()
    {
        return position;
    }

    /**
    What to tell the user about a vertex that the map has not; empty for a vertex of the map
    */
    public String getNote()
    {
        if ( kind == BSP_VERTEX ) {
            return "BSP only, not in vertices[]";
        }
        if ( kind == TEXTURE_VERTEX ) {
            return "Texture only, not in vertices[]";
        }
        return "";
    }
}
