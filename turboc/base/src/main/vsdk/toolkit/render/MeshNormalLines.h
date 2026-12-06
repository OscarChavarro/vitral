#ifndef __MESH_NORMAL_LINES__
#define __MESH_NORMAL_LINES__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
Line sets that show the normals of triangle arrays (as built by
`TriangleArrayBuilder`: three consecutive vertices per triangle), drawn by
the mesh renderers when the `RendererConfiguration` asks for the vertex
normals or for the triangle normals.

Each line starts a little away from the surface (`NORMAL_START_EPSILON`
times the characteristic size of the mesh) so it is not hidden by the
surface, and is `VERTEX_NORMAL_SCALE` (or `TRIANGLE_NORMAL_SCALE`) times
that size long. The results are arrays of x, y, z coordinates, two points
per line.

C++ counterpart of Java's `vsdk.toolkit.render.MeshNormalLines`.
*/
class MeshNormalLines {
public:
    /// Length of the vertex normals, relative to the characteristic size
    static const double VERTEX_NORMAL_SCALE;
    /// Length of the triangle normals, relative to the characteristic size
    static const double TRIANGLE_NORMAL_SCALE;
    /// Gap between the surface and the lines, relative to the characteristic size
    static const double NORMAL_START_EPSILON;
    /// Smallest characteristic size used
    static const double MINIMUM_SIZE;
    static const ColorRgb VERTEX_NORMAL_COLOR;
    static const ColorRgb TRIANGLE_NORMAL_COLOR;

    /**
    @param positions x, y, z of each vertex
    @param normals x, y, z of the normal of each vertex
    @param vertexCount number of vertices to use (i.e. the front ones)
    @param characteristicSize size of the mesh
    @return one line per vertex, along its normal
    */
    static ArrayList<float> buildVertexNormalLines(
        const ArrayList<float>& positions,
        const ArrayList<float>& normals, int vertexCount,
        double characteristicSize);

    /**
    @param positions x, y, z of each vertex, three vertices per triangle
    @param vertexCount number of vertices to use (i.e. the front ones)
    @param characteristicSize size of the mesh
    @return one line per triangle, from its centroid along its unit normal
    (+z if it is degenerate), turned to point away from the origin
    */
    static ArrayList<float> buildTriangleNormalLines(
        const ArrayList<float>& positions, int vertexCount,
        double characteristicSize);

    /**
    @param vertexCount number of vertices
    @param color color of all of them
    @return r, g, b of each vertex
    */
    static ArrayList<float> buildUniformColors(int vertexCount,
                                                     const ColorRgb& color);

private:
    MeshNormalLines();

    static void addLine(ArrayList<float>& lines, float sx, float sy,
                        float sz, float nx, float ny, float nz, float length);
};

#endif
