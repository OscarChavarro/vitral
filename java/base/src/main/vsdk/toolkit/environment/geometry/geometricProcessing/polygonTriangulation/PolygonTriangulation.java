package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Triangles that cover the interior of a polygon. The vertices of the polygon
come first, loop by loop, so that their indices are the ones of the polygon. The
vertices that the triangulation method adds, if any, follow them.
*/
public class PolygonTriangulation {
    private final ArrayList<Vector2Dd> vertices;
    private int inputVertexCount;

    // Three vertices per triangle
    private final ArrayList<Integer> triangleIndices;

    /** It has the vertices of the polygon, and no triangles. */
    public PolygonTriangulation(Polygon2D polygon) {
        vertices = new ArrayList<>();
        inputVertexCount = 0;
        triangleIndices = new ArrayList<>();
        for (int i = 0; i < polygon.loops.size(); ++i) {
            List<Vertex2D> loop = polygon.loops.get(i).vertices;
            for (int j = 0; j < loop.size(); ++j) {
                vertices.add(new Vector2Dd(loop.get(j).x, loop.get(j).y));
            }
        }
        inputVertexCount = vertices.size();
    }

    /** Returns the index of the new vertex. */
    public int addVertex(Vector2Dd vertex) {
        vertices.add(new Vector2Dd(vertex));
        return vertices.size() - 1;
    }

    /** The vertices must be counterclockwise in a y-up coordinate system. */
    public void addTriangle(int vertexIndex0, int vertexIndex1, int vertexIndex2) {
        triangleIndices.add(vertexIndex0);
        triangleIndices.add(vertexIndex1);
        triangleIndices.add(vertexIndex2);
    }

    public int getInputVertexCount() {
        return inputVertexCount;
    }

    public int getVertexCount() {
        return vertices.size();
    }

    public int getTriangleCount() {
        return triangleIndices.size() / 3;
    }

    public Vector2Dd getVertex(int vertexIndex) {
        return vertices.get(vertexIndex);
    }

    /** The corner is 0, 1 or 2. */
    public int getTriangleVertexIndex(int triangleIndex, int corner) {
        return triangleIndices.get(3 * triangleIndex + corner);
    }

    public Vector2Dd getTriangleVertex(int triangleIndex, int corner) {
        return vertices.get(getTriangleVertexIndex(triangleIndex, corner));
    }

    /** Positive for counterclockwise triangles. */
    public double computeSignedArea(int triangleIndex) {
        Vector2Dd a = getTriangleVertex(triangleIndex, 0);
        Vector2Dd b = getTriangleVertex(triangleIndex, 1);
        Vector2Dd c = getTriangleVertex(triangleIndex, 2);
        return ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)) / 2.0;
    }
}
