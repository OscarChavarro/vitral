package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.contourHierarchy;

import java.util.ArrayList;
import java.util.List;

/**
Connected piece of the interior of a polygon. The outer contour is
counterclockwise and the holes are clockwise.
*/
public final class _FilledRegion {
    private final List<_IndexedVertex> outer;
    private final ArrayList<List<_IndexedVertex>> holes = new ArrayList<>();

    _FilledRegion(List<_IndexedVertex> outer) {
        this.outer = outer;
    }

    public List<_IndexedVertex> getOuter() {
        return outer;
    }

    public ArrayList<List<_IndexedVertex>> getHoles() {
        return holes;
    }
}
