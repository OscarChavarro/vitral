package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper;

/**
 * Similar to _Polygon2DContour but is used in polygon clipping.
 */
public class _Polygon2DContourWA {

    private _CircularDoubleLinkedList<_VertexNode2D> vertices;
    private boolean clipped = false;
    private boolean hole = false;
//    /** Classified signify: is a hole or not. */
//    public boolean isClassified = false;

    public _Polygon2DContourWA() {
        vertices = new _CircularDoubleLinkedList<_VertexNode2D>();
    }

    public void addVertex(double x, double y, double r, double g, double b) {
        vertices.add(new _VertexNode2D(x, y, r, g, b));
    }

    public void addVertex(double x, double y) {
        vertices.add(new _VertexNode2D(x, y));
    }

    public void removeVertex(int ind) {
        vertices.remove(ind);
    }

    public _CircularDoubleLinkedList<_VertexNode2D> getVertices() {
        return vertices;
    }

    public boolean isClipped() {
        return clipped;
    }

    public void setClipped(boolean value) {
        clipped = value;
    }

    public boolean isHole() {
        return hole;
    }

    public void setHole(boolean value) {
        hole = value;
    }
}
