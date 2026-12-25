package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure;

/**
Edge of a triangulation, as one of its two faces and the index in it of the
vertex that is opposite to the edge, or as its two vertices.
*/
public class _HandlePair<First, Second> {
    private final First first;
    private final Second second;

    public _HandlePair(First first, Second second) {
        this.first = first;
        this.second = second;
    }

    /** The handles are compared by identity, and the indexes by value. */
    public boolean equals(_HandlePair<First, Second> other) {
        return first.equals(other.first) && second.equals(other.second);
    }

    public First getFirst() {
        return first;
    }

    public Second getSecond() {
        return second;
    }
}
