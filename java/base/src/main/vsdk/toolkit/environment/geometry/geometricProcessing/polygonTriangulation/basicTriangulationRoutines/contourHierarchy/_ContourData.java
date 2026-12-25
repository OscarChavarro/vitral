package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.contourHierarchy;

import java.util.ArrayList;

final class _ContourData {
    private final ArrayList<_IndexedVertex> vertices = new ArrayList<>();
    private final ArrayList<Integer> childContours = new ArrayList<>();
    private double signedArea;
    private int parentContour = -1;
    private int depth = -1;

    public ArrayList<_IndexedVertex> getVertices() {
        return vertices;
    }

    public ArrayList<Integer> getChildContours() {
        return childContours;
    }

    public double getSignedArea() {
        return signedArea;
    }

    public void setSignedArea(double value) {
        signedArea = value;
    }

    public int getParentContour() {
        return parentContour;
    }

    public void setParentContour(int value) {
        parentContour = value;
    }

    public int getDepth() {
        return depth;
    }

    public void setDepth(int value) {
        depth = value;
    }
}
