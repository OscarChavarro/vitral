package vsdk.toolkit.render.gizmo;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.gizmo.GizmoVertexArrayBuilder;

/**
List of the world space primitives of a gizmo, in the order its 3D painter
adds them, for the renderers that draw them with a depth buffer (the OpenGL
and WebGL adapters). A renderer only walks the list (see
`getPrimitivesInDrawingOrder`) and translates each primitive to its API:

- The opaque primitives are drawn first, with the depth test and depth
  writes, and then the translucent ones (opacity less than 1), blended over
  them and without depth writes.
- The triangle primitives come with the RGBA colors of their vertices, the
  lines and points with their RGB colors, their width (or size) and their
  depth bias (see
  `Primitive.buildPositions`, `Primitive.buildRgbaColors` and
  `Primitive.buildRgbColors`).

Consecutive segments of the same width and depth bias are kept in one
primitive, so they are drawn at once; the same for the points of the same
size and depth bias (`addPoint`, only for the depth buffer adapters: the
painters that write to any `GizmoPrimitiveSink` use segments and polygons).
*/
public class Gizmo3DDrawList implements GizmoPrimitiveSink
{
    /**
    Kind of a primitive, with the meaning of the OpenGL primitive of the
    same name.
    */
    public enum Kind
    {
        TRIANGLES,
        TRIANGLE_STRIP,
        TRIANGLE_FAN,
        /** Independent segments, two vertices each */
        LINES,
        /** Independent points, one vertex each */
        POINTS
    }

    /**
    One primitive of the list. Instances are created by the `add*` methods of
    the list.
    */
    public static class Primitive
    {
        private final Kind kind;
        private final ArrayList<Vector3Dd> vertices;
        private final ArrayList<ColorRgb> colors;
        private final double opacity;
        private final double lineWidth;
        private final double depthBias;

        private Primitive(Kind kind, double opacity, double lineWidth,
                          double depthBias)
        {
            this.kind = kind;
            this.vertices = new ArrayList<Vector3Dd>();
            this.colors = new ArrayList<ColorRgb>();
            this.opacity = opacity;
            this.lineWidth = lineWidth;
            this.depthBias = depthBias;
        }

        private void addVertex(Vector3Dd vertex, ColorRgb color)
        {
            vertices.add(vertex);
            colors.add(color);
        }

        public Kind getKind()
        {
            return kind;
        }

        public int getNumberOfVertices()
        {
            return vertices.size();
        }

        public Vector3Dd getVertex(int i)
        {
            return vertices.get(i);
        }

        public ColorRgb getColor(int i)
        {
            return colors.get(i);
        }

        public double getOpacity()
        {
            return opacity;
        }

        /**
        @return true if the primitive is drawn in the translucent pass
        */
        public boolean isTranslucent()
        {
            return opacity < 1.0;
        }

        /**
        @return width of the lines, in pixels (1 for the triangles, the size
        for the points)
        */
        public double getLineWidth()
        {
            return lineWidth;
        }

        /**
        @return size of the points, in pixels (the same value as
        `getLineWidth`)
        */
        public double getPointSize()
        {
            return lineWidth;
        }

        /**
        @return depth bias, in normalized device coordinates (negative is
        towards the viewer)
        */
        public double getDepthBias()
        {
            return depthBias;
        }

        /**
        @return x, y, z of each vertex
        */
        public float[] buildPositions()
        {
            float[] positions = new float[vertices.size() * 3];

            for ( int i = 0; i < vertices.size(); i++ ) {
                GizmoVertexArrayBuilder.putVertex(positions, i, vertices.get(i));
            }
            return positions;
        }

        /**
        @return r, g, b of each vertex
        */
        public float[] buildRgbColors()
        {
            float[] rgb = new float[colors.size() * 3];

            for ( int i = 0; i < colors.size(); i++ ) {
                GizmoVertexArrayBuilder.putRgb(rgb, i, colors.get(i));
            }
            return rgb;
        }

        /**
        @return r, g, b of each vertex, and the opacity as its alpha
        */
        public float[] buildRgbaColors()
        {
            float[] rgba = new float[colors.size() * 4];

            for ( int i = 0; i < colors.size(); i++ ) {
                GizmoVertexArrayBuilder.putRgba(rgba, i, colors.get(i), opacity);
            }
            return rgba;
        }
    }

    private final ArrayList<Primitive> primitives = new ArrayList<Primitive>();

    public void clear()
    {
        primitives.clear();
    }

    /**
    @return the primitives, in the order they were added
    */
    public ArrayList<Primitive> getPrimitives()
    {
        return primitives;
    }

    /**
    @return the opaque primitives followed by the translucent ones, each
    group in the order they were added
    */
    public ArrayList<Primitive> getPrimitivesInDrawingOrder()
    {
        ArrayList<Primitive> ordered = new ArrayList<Primitive>(primitives.size());

        for ( Primitive p : primitives ) {
            if ( !p.isTranslucent() ) {
                ordered.add(p);
            }
        }
        for ( Primitive p : primitives ) {
            if ( p.isTranslucent() ) {
                ordered.add(p);
            }
        }
        return ordered;
    }

    /**
    @return true if any primitive is translucent
    */
    public boolean hasTranslucentPrimitives()
    {
        for ( Primitive p : primitives ) {
            if ( p.isTranslucent() ) {
                return true;
            }
        }
        return false;
    }

    private void add(Kind kind, Vector3Dd[] vertices, ColorRgb color,
                     double opacity)
    {
        Primitive p = new Primitive(kind, opacity, 1.0, 0.0);

        for ( Vector3Dd v : vertices ) {
            p.addVertex(v, color);
        }
        primitives.add(p);
    }

    /**
    Adds a convex planar polygon, drawn as a triangle fan. Polygons of less
    than 3 vertices are ignored.
    */
    @Override
    public void addPolygon(Vector3Dd[] vertices, ColorRgb color, double opacity)
    {
        if ( vertices.length >= 3 ) {
            add(Kind.TRIANGLE_FAN, vertices, color, opacity);
        }
    }

    /**
    Adds a triangle strip. Strips of less than 3 vertices are ignored.
    */
    @Override
    public void addStrip(Vector3Dd[] strip, ColorRgb color, double opacity)
    {
        if ( strip.length >= 3 ) {
            add(Kind.TRIANGLE_STRIP, strip, color, opacity);
        }
    }

    /**
    Adds a triangle fan. Fans of less than 3 vertices are ignored.
    */
    @Override
    public void addFanTriangles(Vector3Dd[] fan, ColorRgb color, double opacity)
    {
        if ( fan.length >= 3 ) {
            add(Kind.TRIANGLE_FAN, fan, color, opacity);
        }
    }

    /**
    Adds a planar triangle fan, drawn as a triangle fan (its triangles do
    not overlap, so a translucent fan is blended once at each pixel).
    */
    @Override
    public void addFanAsPolygon(Vector3Dd[] fan, ColorRgb color, double opacity)
    {
        addFanTriangles(fan, color, opacity);
    }

    /**
    Adds a list of independent triangles. Lists of less than 3 vertices are
    ignored.
    */
    @Override
    public void addTriangles(Vector3Dd[] triangles, ColorRgb color, double opacity)
    {
        if ( triangles.length >= 3 ) {
            add(Kind.TRIANGLES, triangles, color, opacity);
        }
    }

    /**
    Adds a segment, to the last primitive if it is made of segments of the
    same width and depth bias.
    */
    @Override
    public void addSegment(Vector3Dd p0, Vector3Dd p1, ColorRgb color,
                           double lineWidth, double depthBias)
    {
        Primitive last = primitives.isEmpty() ? null :
            primitives.get(primitives.size() - 1);

        if ( last == null || last.getKind() != Kind.LINES ||
             last.getLineWidth() != lineWidth ||
             last.getDepthBias() != depthBias ) {
            last = new Primitive(Kind.LINES, 1.0, lineWidth, depthBias);
            primitives.add(last);
        }
        last.addVertex(p0, color);
        last.addVertex(p1, color);
    }

    /**
    Adds a point, to the last primitive if it is made of points of the same
    size and depth bias.
    @param p the point
    @param color its color
    @param pointSize size, in pixels
    @param depthBias added to its depth, in normalized device coordinates
    (negative is towards the viewer)
    */
    public void addPoint(Vector3Dd p, ColorRgb color, double pointSize,
                         double depthBias)
    {
        Primitive last = primitives.isEmpty() ? null :
            primitives.get(primitives.size() - 1);

        if ( last == null || last.getKind() != Kind.POINTS ||
             last.getPointSize() != pointSize ||
             last.getDepthBias() != depthBias ) {
            last = new Primitive(Kind.POINTS, 1.0, pointSize, depthBias);
            primitives.add(last);
        }
        last.addVertex(p, color);
    }
}
