package vsdk.toolkit.mathCore.linealAlgebra;

import java.io.Serial;
import java.util.Arrays;
import java.util.Objects;

import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixDimensionMismatchException;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixIndexOutOfBoundsException;

/**
Vector of N components, where N is only known when the program runs: unknowns
of a system of equations, a gradient, the parameters of a function. It is the
vector of {@link MatrixNxM}, and it is neither a row nor a column. It is immutable,
and its components are counted from 0. When N is 2, 3 or 4, use {@link Vector2Dd},
{@link Vector3Dd} or {@link Vector4Dd}.
*/
public final class VectorNDd extends FundamentalEntity
{
    @Serial
    private static final long serialVersionUID = 20261229L;

    private final double[] components;

    /**
    Vector of n components, all of them 0.
    */
    public VectorNDd(int n)
    {
        validateSize(n);
        this.components = new double[n];
    }

    /**
    Vector with a copy of the n values.
    */
    public VectorNDd(int n, double[] values)
    {
        validateSize(n);
        Objects.requireNonNull(values, "Values of the vector cannot be null");
        if ( values.length != n ) {
            throw new MatrixDimensionMismatchException(
                "A vector needs as many values as components");
        }
        this.components = Arrays.copyOf(values, n);
    }

    /**
    Copy constructor.
    */
    public VectorNDd(VectorNDd other)
    {
        this(Objects.requireNonNull(other, "VectorNDd to copy cannot be null").components);
    }

    /** Keeps the array, which has to be new or of another immutable vector. */
    private VectorNDd(double[] ownedComponents)
    {
        this.components = ownedComponents;
    }

    public static VectorNDd copyOf(VectorNDd other)
    {
        return new VectorNDd(other);
    }

    public int getNumComponents()
    {
        return components.length;
    }

    public double getVal(int i)
    {
        validatePosition(i);
        return components[i];
    }

    public VectorNDd withVal(int i, double val)
    {
        validatePosition(i);
        double[] r = components.clone();
        r[i] = val;
        return new VectorNDd(r);
    }

    public VectorNDd add(VectorNDd other)
    {
        validateSameSize(other);
        double[] r = new double[components.length];
        for ( int i = 0; i < r.length; i++ ) {
            r[i] = components[i] + other.components[i];
        }
        return new VectorNDd(r);
    }

    public VectorNDd subtract(VectorNDd other)
    {
        validateSameSize(other);
        double[] r = new double[components.length];
        for ( int i = 0; i < r.length; i++ ) {
            r[i] = components[i] - other.components[i];
        }
        return new VectorNDd(r);
    }

    public VectorNDd multiply(double a)
    {
        double[] r = new double[components.length];
        for ( int i = 0; i < r.length; i++ ) {
            r[i] = a * components[i];
        }
        return new VectorNDd(r);
    }

    public double dotProduct(VectorNDd other)
    {
        validateSameSize(other);
        double accum = 0;
        for ( int i = 0; i < components.length; i++ ) {
            accum += components[i] * other.components[i];
        }
        return accum;
    }

    public double length()
    {
        return Math.sqrt(lengthSquared());
    }

    public double lengthSquared()
    {
        return dotProduct(this);
    }

    /**
    @return this vector with length 1, or the same vector if its length is
    not greater than VSDK.EPSILON
    */
    public VectorNDd normalized()
    {
        double t = lengthSquared();
        if ( t <= VSDK.EPSILON * VSDK.EPSILON ) return this;
        return multiply(1.0 / Math.sqrt(t));
    }

    public boolean epsilonEquals(VectorNDd other)
    {
        return epsilonEquals(other, VSDK.EPSILON);
    }

    public boolean epsilonEquals(VectorNDd other, double epsilon)
    {
        if ( other == null ) {
            return false;
        }
        if ( epsilon < 0.0 ) {
            throw new IllegalArgumentException("epsilon must be >= 0");
        }
        if ( components.length != other.components.length ) {
            return false;
        }
        for ( int i = 0; i < components.length; i++ ) {
            if ( Math.abs(components[i] - other.components[i]) > epsilon ) {
                return false;
            }
        }
        return true;
    }

    /**
    Provides an object to text report conversion, optimized for human
    readability and debugging. Do not use for serialization or persistence
    purposes.
    @return human-readable representation of current vector
    */
    @Override
    public String toString()
    {
        StringBuilder msg = new StringBuilder("<");
        for ( int i = 0; i < components.length; i++ ) {
            if ( i > 0 ) msg.append(", ");
            msg.append(VSDK.formatDouble(components[i]));
        }
        return msg.append(">").toString();
    }

    @Override
    public boolean equals(Object obj)
    {
        if ( this == obj ) return true;
        if ( !(obj instanceof VectorNDd other) ) return false;
        return Arrays.equals(components, other.components);
    }

    @Override
    public int hashCode()
    {
        return Arrays.hashCode(components);
    }

    private static void validateSize(int n)
    {
        if ( n <= 0 ) {
            throw new MatrixDimensionMismatchException(
                "Invalid vector size: number of components must be > 0");
        }
    }

    private void validatePosition(int i)
    {
        if ( i < 0 || i >= components.length ) {
            throw new MatrixIndexOutOfBoundsException("Invalid vector position [" + i + "]");
        }
    }

    private void validateSameSize(VectorNDd other)
    {
        if ( components.length != other.components.length ) {
            throw new MatrixDimensionMismatchException(
                "Both vectors must have the same number of components");
        }
    }
}
