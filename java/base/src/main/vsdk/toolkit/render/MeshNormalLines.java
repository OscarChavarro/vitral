package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;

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
*/
public final class MeshNormalLines
{
    /// Length of the vertex normals, relative to the characteristic size
    public static final double VERTEX_NORMAL_SCALE = 0.10;
    /// Length of the triangle normals, relative to the characteristic size
    public static final double TRIANGLE_NORMAL_SCALE = 0.12;
    /// Gap between the surface and the lines, relative to the characteristic size
    public static final double NORMAL_START_EPSILON = 0.002;
    /// Smallest characteristic size used
    public static final double MINIMUM_SIZE = 1e-6;
    public static final ColorRgb VERTEX_NORMAL_COLOR = new ColorRgb(1.0, 1.0, 0.0);
    public static final ColorRgb TRIANGLE_NORMAL_COLOR = new ColorRgb(0.0, 1.0, 1.0);

    private MeshNormalLines()
    {
    }

    /**
    @param positions x, y, z of each vertex
    @param normals x, y, z of the normal of each vertex
    @param vertexCount number of vertices to use (i.e. the front ones)
    @param characteristicSize size of the mesh
    @return one line per vertex, along its normal
    */
    public static float[] buildVertexNormalLines(float[] positions,
        float[] normals, int vertexCount, double characteristicSize)
    {
        double size = Math.max(MINIMUM_SIZE, characteristicSize);
        float length = (float)(size * VERTEX_NORMAL_SCALE);
        float epsilon = (float)(size * NORMAL_START_EPSILON);
        float[] lines = new float[vertexCount * 6];

        for ( int i = 0; i < vertexCount; i++ ) {
            int k = i * 3;
            addLine(lines, i * 6,
                positions[k] + normals[k] * epsilon,
                positions[k + 1] + normals[k + 1] * epsilon,
                positions[k + 2] + normals[k + 2] * epsilon,
                normals[k], normals[k + 1], normals[k + 2], length);
        }
        return lines;
    }

    /**
    @param positions x, y, z of each vertex, three vertices per triangle
    @param vertexCount number of vertices to use (i.e. the front ones)
    @param characteristicSize size of the mesh
    @return one line per triangle, from its centroid along its unit normal
    (+z if it is degenerate), turned to point away from the origin
    */
    public static float[] buildTriangleNormalLines(float[] positions,
        int vertexCount, double characteristicSize)
    {
        double size = Math.max(MINIMUM_SIZE, characteristicSize);
        float length = (float)(size * TRIANGLE_NORMAL_SCALE);
        float epsilon = (float)(size * NORMAL_START_EPSILON);
        int triangleCount = vertexCount / 3;
        float[] lines = new float[triangleCount * 6];
        float[] p = positions;

        for ( int t = 0; t < triangleCount; t++ ) {
            int k = t * 9;
            float cx = (p[k] + p[k + 3] + p[k + 6]) / 3.0f;
            float cy = (p[k + 1] + p[k + 4] + p[k + 7]) / 3.0f;
            float cz = (p[k + 2] + p[k + 5] + p[k + 8]) / 3.0f;
            float ux = p[k + 3] - p[k];
            float uy = p[k + 4] - p[k + 1];
            float uz = p[k + 5] - p[k + 2];
            float vx = p[k + 6] - p[k];
            float vy = p[k + 7] - p[k + 1];
            float vz = p[k + 8] - p[k + 2];
            float nx = uy * vz - uz * vy;
            float ny = uz * vx - ux * vz;
            float nz = ux * vy - uy * vx;
            float norm = (float)Math.sqrt(nx * nx + ny * ny + nz * nz);

            if ( norm <= 1e-12f ) {
                nx = 0.0f;
                ny = 0.0f;
                nz = 1.0f;
            }
            else {
                nx /= norm;
                ny /= norm;
                nz /= norm;
            }
            if ( nx * cx + ny * cy + nz * cz < 0.0f ) {
                nx = -nx;
                ny = -ny;
                nz = -nz;
            }
            addLine(lines, t * 6, cx + nx * epsilon, cy + ny * epsilon,
                cz + nz * epsilon, nx, ny, nz, length);
        }
        return lines;
    }

    /**
    @param vertexCount number of vertices
    @param color color of all of them
    @return r, g, b of each vertex
    */
    public static float[] buildUniformColors(int vertexCount, ColorRgb color)
    {
        float[] colors = new float[vertexCount * 3];

        for ( int i = 0; i < vertexCount; i++ ) {
            colors[i * 3] = (float)color.getR();
            colors[i * 3 + 1] = (float)color.getG();
            colors[i * 3 + 2] = (float)color.getB();
        }
        return colors;
    }

    private static void addLine(float[] lines, int at, float sx, float sy,
        float sz, float nx, float ny, float nz, float length)
    {
        lines[at] = sx;
        lines[at + 1] = sy;
        lines[at + 2] = sz;
        lines[at + 3] = sx + nx * length;
        lines[at + 4] = sy + ny * length;
        lines[at + 5] = sz + nz * length;
    }
}
