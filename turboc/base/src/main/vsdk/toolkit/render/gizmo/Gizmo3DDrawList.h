#ifndef __GIZMO_3D_DRAW_LIST__
#define __GIZMO_3D_DRAW_LIST__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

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
  `Primitive::buildPositions`, `Primitive::buildRgbaColors` and
  `Primitive::buildRgbColors`).

Consecutive segments of the same width and depth bias are kept in one
primitive, so they are drawn at once; the same for the points of the same
size and depth bias (`addPoint`, only for the depth buffer adapters: the
painters that write to any `GizmoPrimitiveSink` use segments and polygons).
*/
class Gizmo3DDrawList : public GizmoPrimitiveSink {
public:
    /**
    Kind of a primitive, with the meaning of the OpenGL primitive of the
    same name.
    */
    /// C++98 replacement of a scoped enumeration: keeps the `Kind::VALUE`
    /// syntax
    class Kind {
      public:
        enum Value {
            TRIANGLES,
            TRIANGLE_STRIP,
            TRIANGLE_FAN,
            /** Independent segments, two vertices each */
            LINES,
            /** Independent points, one vertex each */
            POINTS
        };
        Kind() : value(TRIANGLES) {}
        Kind(Value v) : value(v) {}
        operator Value() const { return value; }
      private:
        Value value;
    };

    /**
    One primitive of the list. Instances are created by the `add*` methods
    of the list.
    */
    class Primitive {
    private:
        Kind kind;
        ArrayList<Vector3Dd> vertices;
        ArrayList<ColorRgb> colors;
        double opacity;
        double lineWidth;
        double depthBias;

    public:
        // Only used by ArrayList
        Primitive();
        Primitive(Kind kind, double opacity, double lineWidth,
                  double depthBias);

        void addVertex(const Vector3Dd& vertex, const ColorRgb& color);
        Kind getKind() const;
        int getNumberOfVertices() const;
        const Vector3Dd& getVertex(int i) const;
        const ColorRgb& getColor(int i) const;
        double getOpacity() const;

        /**
        @return TRUE if the primitive is drawn in the translucent pass
        */
        BOOLEAN isTranslucent() const;

        /**
        @return width of the lines, in pixels (1 for the triangles, the size
        for the points)
        */
        double getLineWidth() const;

        /**
        @return size of the points, in pixels (the same value as
        `getLineWidth`)
        */
        double getPointSize() const;

        /**
        @return depth bias, in normalized device coordinates (negative is
        towards the viewer)
        */
        double getDepthBias() const;

        /**
        @return x, y, z of each vertex
        */
        ArrayList<float> buildPositions() const;

        /**
        @return r, g, b of each vertex
        */
        ArrayList<float> buildRgbColors() const;

        /**
        @return r, g, b of each vertex, and the opacity as its alpha
        */
        ArrayList<float> buildRgbaColors() const;
    };

private:
    ArrayList<Primitive> primitives;

    void add(Kind kind, const ArrayList<Vector3Dd>& vertices,
             const ColorRgb& color, double opacity);

public:
    Gizmo3DDrawList();
    virtual ~Gizmo3DDrawList();

    void clear();

    /**
    @return the primitives, in the order they were added
    */
    const ArrayList<Primitive>& getPrimitives() const;

    /**
    @return the opaque primitives followed by the translucent ones, each
    group in the order they were added
    */
    ArrayList<Primitive> getPrimitivesInDrawingOrder() const;

    /**
    @return TRUE if any primitive is translucent
    */
    BOOLEAN hasTranslucentPrimitives() const;

    /**
    Adds a convex planar polygon, drawn as a triangle fan. Polygons of less
    than 3 vertices are ignored.
    */
    virtual void addPolygon(const ArrayList<Vector3Dd>& vertices,
                            const ColorRgb& color, double opacity);

    /**
    Adds a triangle strip. Strips of less than 3 vertices are ignored.
    */
    virtual void addStrip(const ArrayList<Vector3Dd>& strip,
                          const ColorRgb& color, double opacity);

    /**
    Adds a triangle fan. Fans of less than 3 vertices are ignored.
    */
    virtual void addFanTriangles(const ArrayList<Vector3Dd>& fan,
                                 const ColorRgb& color,
                                 double opacity);

    /**
    Adds a planar triangle fan, drawn as a triangle fan (its triangles do
    not overlap, so a translucent fan is blended once at each pixel).
    */
    virtual void addFanAsPolygon(const ArrayList<Vector3Dd>& fan,
                                 const ColorRgb& color,
                                 double opacity);

    /**
    Adds a list of independent triangles. Lists of less than 3 vertices are
    ignored.
    */
    virtual void addTriangles(const ArrayList<Vector3Dd>& triangles,
                              const ColorRgb& color, double opacity);

    /**
    Adds a segment, to the last primitive if it is made of segments of the
    same width and depth bias.
    */
    virtual void addSegment(const Vector3Dd& p0, const Vector3Dd& p1,
                            const ColorRgb& color, double lineWidth,
                            double depthBias);

    /**
    Adds a point, to the last primitive if it is made of points of the same
    size and depth bias.
    @param p the point
    @param color its color
    @param pointSize size, in pixels
    @param depthBias added to its depth, in normalized device coordinates
    (negative is towards the viewer)
    */
    void addPoint(const Vector3Dd& p, const ColorRgb& color,
                  double pointSize, double depthBias);
};

#endif
