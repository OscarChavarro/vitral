package vsdk.toolkit.common.dataStructures;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

final class KDQuery<T> {
    private Vector3Dd point;
    private int wanted;
    private int found;
    private T[] results;
    private double[] distances;
    private double maximumDistance;
    private double squaredRadius;
    private int excludeFlags;

    public Vector3Dd getPoint() {
        return point;
    }

    public void setPoint(Vector3Dd value) {
        point = value;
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

    public T[] getResults() {
        return results;
    }

    public void setResults(T[] value) {
        results = value;
    }

    public double[] getDistances() {
        return distances;
    }

    public void setDistances(double[] value) {
        distances = value;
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
