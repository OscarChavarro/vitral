package vsdk.toolkit.fixtures;

// Java basic classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.gizmo.GizmoPrimitiveSink;

/**
Geometry of a sample scene used by the examples: a cross of four corridors
(along +x, +y, -x and -y) around a square room centered at the origin, with
a floor at z = 0 and a ceiling at z = `getHeight()`, all of them made of
square tiles separated by `getInterSpace()`. The tiles face the inside of
the corridors (they are meant to be drawn with back face culling).

`paint` adds the tiles as opaque triangles, in groups of the same color:

- The floor (`FLOOR_COLOR`): the room, then the four corridors.
- The ceiling (`CEILING_COLOR`): the room, then the four corridors.
- The walls at the end of the corridors (`END_WALL_COLORS`, one per
  corridor).
- For each corridor, its two side walls (`SIDE_WALL_COLOR`).

The corridors are copies of the one along -x, turned 0, 90, 180 and 270
degrees around z; the ceiling is the floor turned 180 degrees around x and
raised to the height of the corridor.

The OpenGL adapters (`Jogl2SimpleCorridorSample`, `Jogl4SimpleCorridorSample`)
only draw these triangles.
*/
public class SimpleCorridorSample
{
    public static final ColorRgb FLOOR_COLOR = new ColorRgb(0.5, 0.5, 0.9);
    public static final ColorRgb CEILING_COLOR = new ColorRgb(0.0, 0.0, 1.0);
    public static final ColorRgb[] END_WALL_COLORS = {
        new ColorRgb(0.9, 0.5, 0.5),
        new ColorRgb(0.5, 0.9, 0.5),
        new ColorRgb(1.0, 0.0, 0.0),
        new ColorRgb(0.0, 1.0, 0.0)
    };
    public static final ColorRgb SIDE_WALL_COLOR = new ColorRgb(0.9, 0.5, 0.8);
    /// Distance under the floor of the tiles of the room
    public static final double ROOM_FLOOR_OFFSET = 0.005;
    /// Distance under the floor of the tiles of the corridors
    public static final double CORRIDOR_FLOOR_OFFSET = 0.001;

    private final double width;
    private final int widthTiles;
    private final double length;
    private final int lengthTiles;
    private final double height;
    private final int heightTiles;
    private final double interSpace;

    /**
    A corridor 6 wide (6 tiles), 20 long (20 tiles) and 4 high (4 tiles),
    with 0.05 between tiles.
    */
    public SimpleCorridorSample()
    {
        width = 6;
        widthTiles = 6;
        length = 20;
        lengthTiles = 20;
        height = 4;
        heightTiles = 4;
        interSpace = 0.05;
    }

    public double getWidth()
    {
        return width;
    }

    public int getWidthTiles()
    {
        return widthTiles;
    }

    public double getLength()
    {
        return length;
    }

    public int getLengthTiles()
    {
        return lengthTiles;
    }

    public double getHeight()
    {
        return height;
    }

    public int getHeightTiles()
    {
        return heightTiles;
    }

    public double getInterSpace()
    {
        return interSpace;
    }

    /**
    Adds the tiles, as triangles, in the order of the class description.
    @param outRef sink receiving the triangles
    */
    /// BORROW: `outRef`: valid during the call.
    public void paint(GizmoPrimitiveSink outRef)
    {
        if ( outRef == null ) {
            return;
        }
        ArrayList<Vector3Dd> t = new ArrayList<Vector3Dd>();

        addTilesCenter(t, 0, false, 0);
        flush(outRef, t, FLOOR_COLOR);
        for ( int i = 0; i < 4; i++ ) {
            addTilesLong(t, 90 * i, false, 0);
            flush(outRef, t, FLOOR_COLOR);
        }

        addTilesCenter(t, 0, true, height);
        flush(outRef, t, CEILING_COLOR);
        for ( int i = 0; i < 4; i++ ) {
            addTilesLong(t, 90 * i, true, height);
            flush(outRef, t, CEILING_COLOR);
        }

        for ( int i = 0; i < 4; i++ ) {
            addTilesWallA(t, 90 * i);
            flush(outRef, t, END_WALL_COLORS[i]);
        }

        for ( int i = 0; i < 4; i++ ) {
            addTilesWallB(t, 90 * i);
            flush(outRef, t, SIDE_WALL_COLOR);
            addTilesWallC(t, 90 * i);
            flush(outRef, t, SIDE_WALL_COLOR);
        }
    }

    /// BORROW: `outRef`: valid during the call.
    private static void flush(GizmoPrimitiveSink outRef, ArrayList<Vector3Dd> t,
                              ColorRgb color)
    {
        outRef.addTriangles(t.toArray(new Vector3Dd[0]), color, 1.0);
        t.clear();
    }

    private void addTilesCenter(ArrayList<Vector3Dd> t, double rotZDeg,
                                boolean flipYZ, double translateZ)
    {
        double da = width / ((double)widthTiles);
        double e = ROOM_FLOOR_OFFSET;
        double s = interSpace / 2;

        for ( int i = 0; i < widthTiles; i++ ) {
            double x = -width/2 + i * da;
            for ( int j = 0; j < widthTiles; j++ ) {
                double y = -width/2 + j * da;
                addQuad(t,
                    x + s, y + s, -e,
                    x + da - s, y + s, -e,
                    x + da - s, y + da - s, -e,
                    x + s, y + da - s, -e,
                    rotZDeg, flipYZ, translateZ);
            }
        }
    }

    private void addTilesLong(ArrayList<Vector3Dd> t, double rotZDeg,
                              boolean flipYZ, double translateZ)
    {
        double da = width / ((double)widthTiles);
        double db = length / ((double)lengthTiles);
        double e = CORRIDOR_FLOOR_OFFSET;
        double s = interSpace / 2;

        for ( int i = 0; i < lengthTiles; i++ ) {
            double x = -width/2 - length + i * db;
            for ( int j = 0; j < widthTiles; j++ ) {
                double y = -width/2 + j * da;
                addQuad(t,
                    x + s, y + s, -e,
                    x + da - s, y + s, -e,
                    x + da - s, y + da - s, -e,
                    x + s, y + da - s, -e,
                    rotZDeg, flipYZ, translateZ);
            }
        }
    }

    private void addTilesWallA(ArrayList<Vector3Dd> t, double rotZDeg)
    {
        double da = width / ((double)widthTiles);
        double dc = height / ((double)heightTiles);
        double s = interSpace / 2;
        double x = -width/2 - length;

        for ( int i = 0; i < heightTiles; i++ ) {
            double z = i * dc;
            for ( int j = 0; j < widthTiles; j++ ) {
                double y = -width/2 + j * da;
                addQuad(t,
                    x, y + s, z + dc - s,
                    x, y + s, z + s,
                    x, y + da - s, z + s,
                    x, y + da - s, z + dc - s,
                    rotZDeg, false, 0);
            }
        }
    }

    private void addTilesWallB(ArrayList<Vector3Dd> t, double rotZDeg)
    {
        double db = length / ((double)lengthTiles);
        double dc = height / ((double)heightTiles);
        double s = interSpace / 2;
        double x = -width/2;

        for ( int i = 0; i < heightTiles; i++ ) {
            double z = i * dc;
            for ( int j = 0; j < lengthTiles; j++ ) {
                double y = width/2 + j * db;
                addQuad(t,
                    x, y + s, z + dc - s,
                    x, y + s, z + s,
                    x, y + db - s, z + s,
                    x, y + db - s, z + dc - s,
                    rotZDeg, false, 0);
            }
        }
    }

    private void addTilesWallC(ArrayList<Vector3Dd> t, double rotZDeg)
    {
        double db = length / ((double)lengthTiles);
        double dc = height / ((double)heightTiles);
        double s = interSpace / 2;
        double y = width/2;

        for ( int i = 0; i < lengthTiles; i++ ) {
            double x = -width/2 - length + i * db;
            for ( int j = 0; j < heightTiles; j++ ) {
                double z = j * dc;
                addQuad(t,
                    x + s, y, z + s,
                    x + db - s, y, z + s,
                    x + db - s, y, z + dc - s,
                    x + s, y, z + dc - s,
                    rotZDeg, false, 0);
            }
        }
    }

    /**
    Adds a quad as the triangles (1, 2, 3) and (1, 3, 4).
    */
    private static void addQuad(ArrayList<Vector3Dd> t,
        double x1, double y1, double z1,
        double x2, double y2, double z2,
        double x3, double y3, double z3,
        double x4, double y4, double z4,
        double rotZDeg, boolean flipYZ, double translateZ)
    {
        Vector3Dd p1 = place(x1, y1, z1, rotZDeg, flipYZ, translateZ);
        Vector3Dd p2 = place(x2, y2, z2, rotZDeg, flipYZ, translateZ);
        Vector3Dd p3 = place(x3, y3, z3, rotZDeg, flipYZ, translateZ);
        Vector3Dd p4 = place(x4, y4, z4, rotZDeg, flipYZ, translateZ);

        t.add(p1);
        t.add(p2);
        t.add(p3);
        t.add(p1);
        t.add(p3);
        t.add(p4);
    }

    /**
    @return the point turned 180 degrees around x (if flipYZ), then rotZDeg
    degrees around z, then raised translateZ along z
    */
    private static Vector3Dd place(double x, double y, double z,
                                   double rotZDeg, boolean flipYZ,
                                   double translateZ)
    {
        double ty = flipYZ ? -y : y;
        double tz = flipYZ ? -z : z;
        double angle = Math.toRadians(rotZDeg);
        double cos = Math.cos(angle);
        double sin = Math.sin(angle);

        return new Vector3Dd(x * cos - ty * sin, x * sin + ty * cos,
            tz + translateZ);
    }
}
