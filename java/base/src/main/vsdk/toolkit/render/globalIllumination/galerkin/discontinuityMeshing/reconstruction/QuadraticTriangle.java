package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
A triangle of the local mesh of a patch with a quadratic radiance: values at
its 3 vertices and at the midpoints of its 3 edges (the midpoint of the edge
from vertex i to vertex i + 1 is node 3 + i), interpolated with the
quadratic Lagrange basis in barycentric coordinates. Immutable.
*/
public final class QuadraticTriangle {
    private static final int NUMBER_OF_NODES = 6;

    private final Vector2Dd[] vertex;
    private final ColorRgb[] node;
    private final double doubleArea;

    /**
    @param a the first vertex in the frame of the patch, counter clockwise
    @param b the second vertex
    @param c the third vertex
    @param valuesRef the 6 node values: the vertices, then the edge midpoints
    */
    /// BORROW: `valuesRef`: valid during the call.
    public QuadraticTriangle(Vector2Dd a, Vector2Dd b, Vector2Dd c, ColorRgb[] valuesRef) {
        doubleArea = (b.x() - a.x()) * (c.y() - a.y()) - (c.x() - a.x()) * (b.y() - a.y());
        vertex = new Vector2Dd[] {a, b, c};
        node = new ColorRgb[NUMBER_OF_NODES];
        for ( int i = 0; i < NUMBER_OF_NODES; i++ ) {
            node[i] = valuesRef[i];
        }
    }

    public Vector2Dd getVertex(int i) {
        return vertex[i];
    }

    /** The barycentric coordinates of the point; returns the smallest one (negative outside) */
    /// BORROW: `lambdaRef`: valid during the call.
    public double barycentric(Vector2Dd point, double[] lambdaRef) {
        if ( doubleArea <= 0.0 ) {
            lambdaRef[0] = 1.0 / 3.0;
            lambdaRef[1] = 1.0 / 3.0;
            lambdaRef[2] = 1.0 / 3.0;
            return -1.0;
        }
        double smallest = 1.0;
        for ( int i = 0; i < 3; i++ ) {
            final Vector2Dd p = vertex[(i + 1) % 3];
            final Vector2Dd q = vertex[(i + 2) % 3];
            lambdaRef[i] = ((q.x() - p.x()) * (point.y() - p.y()) - (point.x() - p.x()) * (q.y() - p.y())) / doubleArea;
            if ( lambdaRef[i] < smallest ) {
                smallest = lambdaRef[i];
            }
        }
        return smallest;
    }

    /** The interpolated radiance at the barycentric coordinates, clamped to zero below */
    /// BORROW: `lambdaRef`: valid during the call.
    public ColorRgb valueAt(double[] lambdaRef) {
        ColorRgb value = new ColorRgb(0.0, 0.0, 0.0);
        for ( int i = 0; i < 3; i++ ) {
            value = value.addScaled(lambdaRef[i] * (2.0 * lambdaRef[i] - 1.0), node[i]);
            value = value.addScaled(4.0 * lambdaRef[i] * lambdaRef[(i + 1) % 3], node[3 + i]);
        }
        return new ColorRgb(
            value.getR() > 0.0 ? value.getR() : 0.0,
            value.getG() > 0.0 ? value.getG() : 0.0,
            value.getB() > 0.0 ? value.getB() : 0.0);
    }
}
