package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure;

import java.util.ArrayList;
import java.util.function.Supplier;

/**
Value for each one of the vertices, or of the faces, of a triangulation.
They are in the order of the time stamps, that are consecutive numbers.
*/
public class _HandleMap<Handle extends _CompactContainerElement, Value> {
    private final ArrayList<Value> values;
    private final Supplier<Value> initialValue;

    /** `initial` is called for each one of the handles, so that they do not share their values. */
    public _HandleMap(Supplier<Value> initial) {
        values = new ArrayList<>();
        initialValue = initial;
    }

    public Value get(Handle handle) {
        int position = handle.getTimeStamp();
        while (values.size() <= position)
            values.add(initialValue.get());
        return values.get(position);
    }

    public void set(Handle handle, Value value) {
        get(handle);
        values.set(handle.getTimeStamp(), value);
    }

    public void clear() {
        values.clear();
    }
}
