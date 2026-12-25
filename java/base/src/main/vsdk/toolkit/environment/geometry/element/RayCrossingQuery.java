package vsdk.toolkit.environment.geometry.element;

public class RayCrossingQuery {
    private double minT, maxT, minimumChordSquared, minimumExteriorApproach;
    public RayCrossingQuery(double minT, double maxT) { this(minT, maxT, 0, Double.NEGATIVE_INFINITY); }
    public RayCrossingQuery(double minT, double maxT, double minimumChordSquared) { this(minT, maxT, minimumChordSquared, Double.NEGATIVE_INFINITY); }
    public RayCrossingQuery(double minT, double maxT, double minimumChordSquared, double minimumExteriorApproach) {
        this.minT = minT; this.maxT = maxT; this.minimumChordSquared = minimumChordSquared; this.minimumExteriorApproach = minimumExteriorApproach;
    }

    public double getMinT() { return minT; }
    public void setMinT(double value) { minT = value; }
    public double getMaxT() { return maxT; }
    public void setMaxT(double value) { maxT = value; }
    public double getMinimumChordSquared() { return minimumChordSquared; }
    public void setMinimumChordSquared(double value) { minimumChordSquared = value; }
    public double getMinimumExteriorApproach() { return minimumExteriorApproach; }
    public void setMinimumExteriorApproach(double value) { minimumExteriorApproach = value; }
}
