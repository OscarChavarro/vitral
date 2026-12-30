package vsdk.toolkit.environment.scene.doom;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A convex polygon of a map of the Doom engine, as the engine shows it: a
floor, a ceiling or a part of a wall, its image (the name of a flat or of a
wall texture; empty for a part of a wall whose texture is missing), the
light level it is drawn with, and its vertices, counterclockwise seen from
the side the player sees it from, with the texel of the image at each one.

Texels are (column, row) of the image, rows from the top, and repeat with
the size of the image. Those of a scrolling surface move: at each tic the
image is one column further, so that it goes to the left.
*/
public class DoomSurface
{
    public static final int FLOOR = 0;
    public static final int CEILING = 1;
    public static final int WALL = 2;
    public static final int NO_SIDE_PART = -1;

    private final int kind;
    private final String image;
    private final int lightLevel;
    private final ArrayList<Vector3Dd> vertices;
    private final ArrayList<Vector2Dd> texels;
    private final boolean scrolling;
    private final int sidePart;

    public DoomSurface()
    {
        this(FLOOR, "", 0, new ArrayList<Vector3Dd>(), new ArrayList<Vector2Dd>());
    }

    /**
    vertices and texels have the same size
    */
    public DoomSurface(int inKind, String inImage, int inLightLevel, ArrayList<Vector3Dd> inVertices,
                       ArrayList<Vector2Dd> inTexels)
    {
        this(inKind, inImage, inLightLevel, inVertices, inTexels, false, NO_SIDE_PART);
    }

    /**
    The same, for a wall: whether its image scrolls, and the part of its side that it is
    */
    public DoomSurface(int inKind, String inImage, int inLightLevel, ArrayList<Vector3Dd> inVertices,
                       ArrayList<Vector2Dd> inTexels, boolean inScrolling, int inSidePart)
    {
        kind = inKind;
        image = inImage;
        lightLevel = inLightLevel;
        vertices = new ArrayList<Vector3Dd>(inVertices);
        texels = new ArrayList<Vector2Dd>(inTexels);
        scrolling = inScrolling;
        sidePart = inSidePart;
    }

    public int getKind()
    {
        return kind;
    }

    /**
    Whether its image is a flat (floors and ceilings) or a wall texture
    */
    public boolean isFlat()
    {
        return kind != WALL;
    }

    public String getImage()
    {
        return image;
    }

    public int getLightLevel()
    {
        return lightLevel;
    }

    public ArrayList<Vector3Dd> getVertices()
    {
        return vertices;
    }

    public ArrayList<Vector2Dd> getTexels()
    {
        return texels;
    }

    public boolean isScrolling()
    {
        return scrolling;
    }

    /**
    The part of its side that a wall is (DoomMapDynamicState.UPPER, MIDDLE or LOWER), or NO_SIDE_PART
    */
    public int getSidePart()
    {
        return sidePart;
    }
}
