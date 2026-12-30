package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.RayHit;

/**
A height field as a surface, as the VRML 97 `ElevationGrid` (6.17): a grid
of `xDimension` x `zDimension` points where point (i, j) is at
(i * xSpacing, height[i + j * xDimension], j * zSpacing). VITRAL's
`HeightFieldSolid`, by contrast, is the solid block below a height field.

Each grid cell (i, j)-(i + 1, j + 1) is the pair of triangles split along
its diagonal from (i + 1, j) to (i, j + 1), as in `HeightFieldSolid`: the
surface is exact for any heights, also where the four corners are not on a
plane. With `ccw` true the front of the surface looks at +Y.

Optional data, kept as given:
- normals per point or per cell (`normalPerVertex`); per point they are
interpolated over each triangle, per cell they are constant;
- colors per point or per cell (`colorPerVertex`);
- texture coordinates per point; without them, s goes from 0 to 1 along
+X and t from 0 to 1 along +Z;
- `solid` and `creaseAngle` (radians, not applied: without normals the
triangles are shaded flat).

The surface index of a hit is 2 * (i + j * (xDimension - 1)) for the
triangle at (i, j) and that plus 1 for the one at (i + 1, j + 1).

It is valid when the lists have the sizes of the grid; an invalid one has
no polygons and indeterminate bounds. Grids with fewer than 2 points along
a side have no polygons. The surface is immutable.
*/
public class ElevationGridSurface extends PolygonalSurface {
    private int xDimension;

    private int zDimension;

    private double xSpacing;

    private double zSpacing;

    private ArrayList<Double> heights;

    private ArrayList<Vector3Dd> normals;

    private boolean normalPerVertex;

    private ArrayList<ColorRgb> colors;

    private boolean colorPerVertex;

    private ArrayList<Vector2Dd> textureCoordinates;

    private boolean ccw;

    private boolean solid;

    private double creaseAngle;

    private static boolean isValid(int xDimension, int zDimension, ArrayList<Double> heights, ArrayList<Vector3Dd> normals, boolean normalPerVertex, ArrayList<ColorRgb> colors, boolean colorPerVertex, ArrayList<Vector2Dd> textureCoordinates)
    {
        if ( xDimension < 0 || zDimension < 0 ) {
            return false;
        }
        long points = (long)xDimension * zDimension;
        long cells = xDimension > 1 && zDimension > 1 ?
            (long)(xDimension - 1) * (zDimension - 1) : 0;
        return heights.size() == points &&
            (normals.size() == 0 || normals.size() == (normalPerVertex ? points : cells)) &&
            (colors.size() == 0 || colors.size() == (colorPerVertex ? points : cells)) &&
            (textureCoordinates.size() == 0 || textureCoordinates.size() == points);
    }

    private static PolygonMesh buildMesh(int xDimension, int zDimension, double xSpacing, double zSpacing, ArrayList<Double> heights, ArrayList<Vector3Dd> normals, boolean normalPerVertex, ArrayList<ColorRgb> colors, boolean colorPerVertex, ArrayList<Vector2Dd> textureCoordinates, boolean ccw)
    {
        ArrayList<Vector3Dd> positions = new ArrayList<Vector3Dd>();
        ArrayList<ArrayList<Integer> > triangles = new ArrayList<ArrayList<Integer> >();
        ArrayList<Vector3Dd> pointNormals = new ArrayList<Vector3Dd>();
        ArrayList<Vector2Dd> pointTextureCoordinates = new ArrayList<Vector2Dd>();
        if ( !isValid(xDimension, zDimension, heights, normals, normalPerVertex,
                 colors, colorPerVertex, textureCoordinates) ) {
            return new PolygonMesh(positions, triangles);
        }
        for ( int j = 0; j < zDimension; j++ ) {
            for ( int i = 0; i < xDimension; i++ ) {
                int k = i + j * xDimension;
                positions.add(new Vector3Dd(i * xSpacing, heights.get(k), j * zSpacing));
                if ( textureCoordinates.size() > 0 ) {
                    pointTextureCoordinates.add(textureCoordinates.get(k));
                } else {
                    pointTextureCoordinates.add(new Vector2Dd(xDimension > 1 ? i / (double)(xDimension - 1) : 0,
                        zDimension > 1 ? j / (double)(zDimension - 1) : 0));
                }
                if ( normals.size() > 0 && normalPerVertex ) {
                    pointNormals.add(normals.get(k));
                }
            }
        }
        for ( int j = 0; j + 1 < zDimension; j++ ) {
            for ( int i = 0; i + 1 < xDimension; i++ ) {
                // Corners a = (i, j), b = (i, j + 1), c = (i + 1, j + 1),
                // d = (i + 1, j): a, b, c, d is counterclockwise seen from +Y
                int a = i + j * xDimension;
                int b = a + xDimension;
                int c = b + 1;
                int d = a + 1;
                int[] first = { a, b, d };
                int[] second = { b, c, d };
                ArrayList<Integer> t1 = new ArrayList<Integer>();
                ArrayList<Integer> t2 = new ArrayList<Integer>();
                for ( int k = 0; k < 3; k++ ) {
                    t1.add(ccw ? first[k] : first[2 - k]);
                    t2.add(ccw ? second[k] : second[2 - k]);
                }
                triangles.add(t1);
                triangles.add(t2);
            }
        }
        return new PolygonMesh(positions, triangles, pointNormals,
            new ArrayList<ColorRgb>(), pointTextureCoordinates, true, false, 0.0);
    }

    /** The normal of the cell, when the normals are given per cell. */
    /// BORROW: `hitRef`: valid during the call.
    @Override
    protected void refineDetail(int face, boolean normalReversed, RayHit hitRef)
    {
        if ( normals.size() == 0 || normalPerVertex || !hitRef.needsNormal() ) {
            return;
        }
        Vector3Dd normal = normals.get(face / 2);
        if ( normal.length() > 0 ) {
            normal = normal.normalized();
            hitRef.setNormal(normalReversed ? normal.multiply(-1) : normal);
            hitRef.markDetailAvailable(RayHit.DETAIL_NORMAL);
        }
    }

    /**
    A grid without optional data, `ccw` and `solid` true, crease angle 0
    (the defaults of VRML 97).
    */
    public ElevationGridSurface(int xDimension, int zDimension, double xSpacing, double zSpacing, ArrayList<Double> heights)
    {
        this(xDimension, zDimension, xSpacing, zSpacing, heights,
        new ArrayList<Vector3Dd>(), true, new ArrayList<ColorRgb>(), true,
        new ArrayList<Vector2Dd>(), true, true, 0.0);
        
    }

    public ElevationGridSurface(int xDimension, int zDimension, double xSpacing, double zSpacing, ArrayList<Double> heights, ArrayList<Vector3Dd> normals, boolean normalPerVertex, ArrayList<ColorRgb> colors, boolean colorPerVertex, ArrayList<Vector2Dd> textureCoordinates, boolean ccw, boolean solid, double creaseAngle)
    {
        super(buildMesh(xDimension, zDimension, xSpacing, zSpacing,
        heights, normals, normalPerVertex, colors, colorPerVertex, textureCoordinates, ccw));
        this.xDimension = xDimension;
        this.zDimension = zDimension;
        this.xSpacing = xSpacing;
        this.zSpacing = zSpacing;
        this.heights = new ArrayList<Double>(heights);
        this.normals = new ArrayList<Vector3Dd>(normals);
        this.normalPerVertex = normalPerVertex;
        this.colors = new ArrayList<ColorRgb>(colors);
        this.colorPerVertex = colorPerVertex;
        this.textureCoordinates = new ArrayList<Vector2Dd>(textureCoordinates);
        this.ccw = ccw;
        this.solid = solid;
        this.creaseAngle = creaseAngle;
        
    }


    public int getXDimension()
    {
        return xDimension;
    }

    public int getZDimension()
    {
        return zDimension;
    }

    public double getXSpacing()
    {
        return xSpacing;
    }

    public double getZSpacing()
    {
        return zSpacing;
    }

    /** @return the height of point (i, j) */
    public double getHeight(int i, int j)
    {
        return heights.get(i + j * xDimension);
    }

    public ArrayList<Double> getHeights()
    {
        return heights;
    }

    public ArrayList<Vector3Dd> getNormals()
    {
        return normals;
    }

    public boolean isNormalPerVertex()
    {
        return normalPerVertex;
    }

    public ArrayList<ColorRgb> getColors()
    {
        return colors;
    }

    public boolean isColorPerVertex()
    {
        return colorPerVertex;
    }

    public ArrayList<Vector2Dd> getTextureCoordinates()
    {
        return textureCoordinates;
    }

    public boolean isCcw()
    {
        return ccw;
    }

    public boolean isSolid()
    {
        return solid;
    }

    public double getCreaseAngle()
    {
        return creaseAngle;
    }

    public boolean isValid()
    {
        return isValid(xDimension, zDimension, heights, normals, normalPerVertex,
            colors, colorPerVertex, textureCoordinates);
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public Geometry copyGeometry()
    {
        return new ElevationGridSurface(xDimension, zDimension, xSpacing, zSpacing,
            heights, normals, normalPerVertex, colors, colorPerVertex, textureCoordinates, ccw,
            solid, creaseAngle);
    }

    @Override
    public void getBounds(GeometryBounds result)
    {
        if ( !isValid() ) {
            result.setIndeterminate();
            return;
        }
        super.getBounds(result);
    }
}
