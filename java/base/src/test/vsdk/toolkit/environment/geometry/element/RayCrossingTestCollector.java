package vsdk.toolkit.environment.geometry.element;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.Geometry;

/** Port of the cpp test helper `RayCrossingTestCollector`. */
public class RayCrossingTestCollector implements RayCrossingSink {
    public final ArrayList<Double> roots = new ArrayList<>();
    public final ArrayList<RayCrossingKind> kinds = new ArrayList<>();
    public final ArrayList<Geometry> geometries = new ArrayList<>();
    public final ArrayList<Integer> surfaceIndices = new ArrayList<>();
    public final ArrayList<Integer> instanceCounts = new ArrayList<>();

    public RayCrossingTestCollector() {}

    @Override
    public void crossing(RayCrossing event)
    {
        roots.add(event.getT());
        kinds.add(event.getKind());
        geometries.add(event.getGeometry());
        surfaceIndices.add((int)event.getSurfaceIndex());
        instanceCounts.add((int)event.getInstanceCount());
    }
}
