package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

// The plane normal[0] x + normal[1] y + normal[2] z + constantCoefficient = 0
public class ShaftPlane {
    private double[] normal = new double[3];
    private double constantCoefficient;

    /// BORROW (return): attribute `normal`.
    public double[] getNormal() {
        return normal;
    }

    public double getConstantCoefficient() {
        return constantCoefficient;
    }

    public void setConstantCoefficient(double value) {
        constantCoefficient = value;
    }
}
