package vsdk.toolkit.environment.geometry.volume;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The coefficients that `QuadricRayExpansion` reads: a `QuadricSurface` or a row
of a table of coefficients (`QuadricCoefficients`).

Java adaptation: in cpp the functions of `QuadricRayExpansion` are templates
on the class of the quadric; Java needs an interface that says what it has.
*/
public interface QuadricCoefficientSource {
    Vector3Dd squareCoefficients();

    Vector3Dd mixedCoefficients();

    Vector3Dd linearCoefficients();

    double constantCoefficient();
}
