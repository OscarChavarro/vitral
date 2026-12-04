package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.contourHierarchy;

/**
Vertex of a contour, with its position in the input polygon (all the contours
concatenated, from 0).
*/
public final class _IndexedVertex {
    public final double x;
    public final double y;
    public final int originalIndex;

    public _IndexedVertex(double x, double y, int originalIndex) {
        this.x = x;
        this.y = y;
        this.originalIndex = originalIndex;
    }
}
