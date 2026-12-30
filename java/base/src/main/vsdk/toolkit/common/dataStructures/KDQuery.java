package vsdk.toolkit.common.dataStructures;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

final class KDQuery<T> {
    /// BORROW: coordinates in a local array of `KDTree.query`; valid during the query.
    private Vector3Dd pointRef;
    private int wanted;
    private int found;
    /// BORROW: array of the caller of `KDTree.query`; valid during the query.
    private T[] resultsRef;
    /// BORROW: array of the caller of `KDTree.query`, or a local one of it; valid during the query.
    private double[] distancesRef;
    private double maximumDistance;
    private double squaredRadius;
    private int excludeFlags;

    /// BORROW (return): coordinates kept by `KDTree.query`; valid during the query.
    public Vector3Dd getPoint() {
        return pointRef;
    }

    /// BORROW: `valueRef`: coordinates that must live during the query.
    public void setPoint(Vector3Dd valueRef) {
        pointRef = valueRef;
    }

    public int getWanted() {
        return wanted;
    }

    public void setWanted(int value) {
        wanted = value;
    }

    public int getFound() {
        return found;
    }

    public void setFound(int value) {
        found = value;
    }

    /// BORROW (return): array of the caller of `KDTree.query`; valid during the query.
    public T[] getResults() {
        return resultsRef;
    }

    /// BORROW: `valueRef`: array that must live during the query.
    public void setResults(T[] valueRef) {
        resultsRef = valueRef;
    }

    /// BORROW (return): array of `KDTree.query` or of its caller; valid during the query.
    public double[] getDistances() {
        return distancesRef;
    }

    /// BORROW: `valueRef`: array that must live during the query.
    public void setDistances(double[] valueRef) {
        distancesRef = valueRef;
    }

    public double getMaximumDistance() {
        return maximumDistance;
    }

    public void setMaximumDistance(double value) {
        maximumDistance = value;
    }

    public double getSquaredRadius() {
        return squaredRadius;
    }

    public void setSquaredRadius(double value) {
        squaredRadius = value;
    }

    public int getExcludeFlags() {
        return excludeFlags;
    }

    public void setExcludeFlags(int value) {
        excludeFlags = value;
    }
}
