package io;

import java.math.BigDecimal;
import java.math.MathContext;
import java.math.RoundingMode;

import model.PolygonTriangulationQuality;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;

/**
The numbers are printed as the C function printf does, so the output is the same
in all the ports of this program.
*/
public class TriangulationPrinter
{
    private static final int SIGNIFICANT_DIGITS = 17;

    /**
    The same as the format %.17g.
    */
    private static String formatGeneral(double value)
    {
        if ( Double.isNaN(value) ) {
            return "nan";
        }
        String sign = isNegative(value) ? "-" : "";
        if ( Double.isInfinite(value) ) {
            return sign + "inf";
        }
        if ( value == 0.0 ) {
            return sign + "0";
        }

        BigDecimal rounded = new BigDecimal(Math.abs(value)).round(
            new MathContext(SIGNIFICANT_DIGITS, RoundingMode.HALF_EVEN));
        int exponent = rounded.precision() - rounded.scale() - 1;
        BigDecimal shortest = rounded.stripTrailingZeros();
        if ( exponent >= -4 && exponent < SIGNIFICANT_DIGITS ) {
            return sign + shortest.toPlainString();
        }

        String digits = shortest.unscaledValue().toString();
        String mantissa = digits.length() == 1 ? digits : digits.charAt(0) + "." + digits.substring(1);
        String exponentDigits = Integer.toString(Math.abs(exponent));
        return sign + mantissa + (exponent < 0 ? "e-" : "e+") +
            (exponentDigits.length() == 1 ? "0" : "") + exponentDigits;
    }

    /**
    The same as the format %.<decimals>f.
    */
    private static String formatFixed(double value, int decimals)
    {
        if ( Double.isNaN(value) ) {
            return "nan";
        }
        String sign = isNegative(value) ? "-" : "";
        if ( Double.isInfinite(value) ) {
            return sign + "inf";
        }
        return sign + new BigDecimal(Math.abs(value)).setScale(decimals, RoundingMode.HALF_EVEN).toPlainString();
    }

    /**
    Also true for the negative zero.
    */
    private static boolean isNegative(double value)
    {
        return value < 0.0 || (value == 0.0 && 1.0 / value < 0.0);
    }

    public static void printConstraintVertices(PolygonTriangulation triangulation)
    {
        int first = triangulation.getInputVertexCount();
        for ( int i = first; i < first + triangulation.getConstraintVertexCount(); ++i ) {
            Vector2Dd vertex = triangulation.getVertex(i);
            System.out.print("constraint vertex #" + i + ": " +
                formatGeneral(vertex.x()) + " " + formatGeneral(vertex.y()) + "\n");
        }
    }

    public static void printAddedVertices(PolygonTriangulation triangulation)
    {
        int first = triangulation.getInputVertexCount() + triangulation.getConstraintVertexCount();
        for ( int i = first; i < triangulation.getVertexCount(); ++i ) {
            Vector2Dd vertex = triangulation.getVertex(i);
            System.out.print("added vertex #" + i + ": " +
                formatGeneral(vertex.x()) + " " + formatGeneral(vertex.y()) + "\n");
        }
    }

    public static void printTriangles(PolygonTriangulation triangulation)
    {
        for ( int triangleIndex = 0; triangleIndex < triangulation.getTriangleCount(); ++triangleIndex ) {
            System.out.print("triangle #" + triangleIndex + ": " +
                triangulation.getTriangleVertexIndex(triangleIndex, 0) + " " +
                triangulation.getTriangleVertexIndex(triangleIndex, 1) + " " +
                triangulation.getTriangleVertexIndex(triangleIndex, 2) + "\n");
        }
    }

    public static void printConstrainedEdges(PolygonTriangulation triangulation)
    {
        for ( int triangleIndex = 0; triangleIndex < triangulation.getTriangleCount(); ++triangleIndex ) {
            for ( int corner = 0; corner < 3; ++corner ) {
                int segment = triangulation.getTriangleEdgeSegment(triangleIndex, corner);
                if ( segment >= 0 ) {
                    System.out.print("constrained edge #" + triangleIndex + "." + corner + ": " + segment + "\n");
                }
            }
        }
    }

    public static void printQuality(PolygonTriangulation triangulation, String algorithmName)
    {
        PolygonTriangulationQuality quality = PolygonTriangulationQuality.measure(triangulation);
        System.out.print(algorithmName + ": " + triangulation.getTriangleCount() + " triangles, angles " +
            formatFixed(quality.getMinimumAngle(), 1) + " to " +
            formatFixed(quality.getMaximumAngle(), 1) + " degrees, regularity " +
            formatFixed(quality.getMeanRegularity(), 3) + " (worst " +
            formatFixed(quality.getMinimumRegularity(), 3) + "), area variation " +
            formatFixed(quality.getAreaVariation(), 3) + "\n");
    }
}
