package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;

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
    @param values the 6 node values: the vertices, then the edge midpoints
    */
    public QuadraticTriangle(Vector2Dd a, Vector2Dd b, Vector2Dd c, ColorRgb[] values) {
        doubleArea = (b.x() - a.x()) * (c.y() - a.y()) - (c.x() - a.x()) * (b.y() - a.y());
        vertex = new Vector2Dd[] {a, b, c};
        node = new ColorRgb[NUMBER_OF_NODES];
        for ( int i = 0; i < NUMBER_OF_NODES; i++ ) {
            node[i] = values[i];
        }
    }

    public Vector2Dd getVertex(int i) {
        return vertex[i];
    }

    /** The barycentric coordinates of the point; returns the smallest one (negative outside) */
    public double barycentric(Vector2Dd point, double[] lambda) {
        if ( doubleArea <= 0.0 ) {
            lambda[0] = 1.0 / 3.0;
            lambda[1] = 1.0 / 3.0;
            lambda[2] = 1.0 / 3.0;
            return -1.0;
        }
        double smallest = 1.0;
        for ( int i = 0; i < 3; i++ ) {
            final Vector2Dd p = vertex[(i + 1) % 3];
            final Vector2Dd q = vertex[(i + 2) % 3];
            lambda[i] = ((q.x() - p.x()) * (point.y() - p.y()) - (point.x() - p.x()) * (q.y() - p.y())) / doubleArea;
            if ( lambda[i] < smallest ) {
                smallest = lambda[i];
            }
        }
        return smallest;
    }

    /** The interpolated radiance at the barycentric coordinates, clamped to zero below */
    public ColorRgb valueAt(double[] lambda) {
        ColorRgb value = new ColorRgb(0.0, 0.0, 0.0);
        for ( int i = 0; i < 3; i++ ) {
            value = value.addScaled(lambda[i] * (2.0 * lambda[i] - 1.0), node[i]);
            value = value.addScaled(4.0 * lambda[i] * lambda[(i + 1) % 3], node[3 + i]);
        }
        return new ColorRgb(
            value.getR() > 0.0 ? value.getR() : 0.0,
            value.getG() > 0.0 ? value.getG() : 0.0,
            value.getB() > 0.0 ? value.getB() : 0.0);
    }
}
