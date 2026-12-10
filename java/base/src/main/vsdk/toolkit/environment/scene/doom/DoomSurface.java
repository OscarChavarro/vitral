package vsdk.toolkit.environment.scene.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

/**
A convex polygon of a map of the Doom engine, as the engine shows it: a
floor, a ceiling or a part of a wall, its image (the name of a flat or of a
wall texture; empty for a part of a wall whose texture is missing), the
light level it is drawn with, and its vertices, counterclockwise seen from
the side the player sees it from, with the texel of the image at each one.

Texels are (column, row) of the image, rows from the top, and repeat with
the size of the image.
*/
public class DoomSurface
{
    public static final int FLOOR = 0;
    public static final int CEILING = 1;
    public static final int WALL = 2;

    private final int kind;
    private final String image;
    private final int lightLevel;
    private final ArrayList<Vector3Dd> vertices;
    private final ArrayList<Vector2Dd> texels;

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
        kind = inKind;
        image = inImage;
        lightLevel = inLightLevel;
        vertices = new ArrayList<Vector3Dd>(inVertices);
        texels = new ArrayList<Vector2Dd>(inTexels);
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
}
