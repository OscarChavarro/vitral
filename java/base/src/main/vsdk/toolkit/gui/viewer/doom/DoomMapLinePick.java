package vsdk.toolkit.gui.viewer.doom;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A horizontal line of the 3D model of a map of the Doom engine that the user picked in a view of the map
(DoomMapLinePicker): its kind, its index among the lines of the map (-1 when only the model has it), the side of the line
where the pointer is and its point that is the nearest to the pointer.
*/
public class DoomMapLinePick
{
    /// A line of the LINEDEFS lump of the map
    public static final int MAP_LINE = 0;
    /// An edge of the polygon of a leaf of the BSP
    public static final int BSP_EDGE = 1;
    /// An edge between the triangles that such a polygon is drawn with
    public static final int TRIANGULATION_EDGE = 2;

    private final int kind;
    private final int line;
    private final int side;
    private final Vector3Dd position;

    public DoomMapLinePick(int inKind, int inLine, int inSide, Vector3Dd inPosition)
    {
        kind = inKind;
        line = inLine;
        side = inSide;
        position = inPosition;
    }

    public int getKind()
    {
        return kind;
    }

    public int getLine()
    {
        return line;
    }

    /**
    The front side (0), at the right of the line, or the back side (1), at its left; -1 for a line that the map has not
    */
    public int getSide()
    {
        return side;
    }

    public Vector3Dd getPosition()
    {
        return position;
    }

    /**
    What to tell the user about a line that the map has not; empty for a line of the map
    @param array the name of the array of the map that has not the line, such as "lineDefs"
    */
    public String getNote(String array)
    {
        if ( kind == BSP_EDGE ) {
            return "BSP only, not in " + array + "[]";
        }
        if ( kind == TRIANGULATION_EDGE ) {
            return "Triangulation only, not in " + array + "[]";
        }
        return "";
    }
}
