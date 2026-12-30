package vsdk.toolkit.environment.geometry.volume;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The ten coefficients of a QuadricSurface by value, for tables that are read
in the innermost loop of a ray query without visiting the surface object.
It has the accessors that QuadricRayExpansion reads.
*/
public final class QuadricCoefficients implements QuadricCoefficientSource {
    private final Vector3Dd square;
    private final Vector3Dd mixed;
    private final Vector3Dd linear;
    private final double constant;

    public QuadricCoefficients()
    {
        square = new Vector3Dd();
        mixed = new Vector3Dd();
        linear = new Vector3Dd();
        constant = 0.0;
    }

    public QuadricCoefficients(QuadricSurface surface)
    {
        square = surface.squareCoefficients();
        mixed = surface.mixedCoefficients();
        linear = surface.linearCoefficients();
        constant = surface.constantCoefficient();
    }

    @Override
    public Vector3Dd squareCoefficients() { return square; }

    @Override
    public Vector3Dd mixedCoefficients() { return mixed; }

    @Override
    public Vector3Dd linearCoefficients() { return linear; }

    @Override
    public double constantCoefficient() { return constant; }
}
