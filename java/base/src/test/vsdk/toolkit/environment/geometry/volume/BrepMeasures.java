package vsdk.toolkit.environment.geometry.volume;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

/** Measures of a boundary representation, independent of the library. */
public final class BrepMeasures
{
    private BrepMeasures()
    {
    }

    /** Volume with sign: positive when the faces look outwards. */
    public static double volume(PolyhedralBoundedSolid solid)
    {
        double[] sum = new double[1];
        visitEdges(solid, (loopStart, start, end) ->
            sum[0] += loopStart.dotProduct(start.crossProduct(end)) / 6);
        return sum[0];
    }

    public static double[] minMax(PolyhedralBoundedSolid solid)
    {
        double[] result = {
            Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE,
            -Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE };
        visitEdges(solid, (loopStart, start, end) -> {
            double[] p = { start.x(), start.y(), start.z() };
            for ( int i = 0; i < 3; i++ ) {
                result[i] = Math.min(result[i], p[i]);
                result[i + 3] = Math.max(result[i + 3], p[i]);
            }
        });
        return result;
    }

    private interface EdgeVisitor
    {
        void visit(Vector3Dd loopStart, Vector3Dd start, Vector3Dd end);
    }

    private static void visitEdges(PolyhedralBoundedSolid solid, EdgeVisitor visitor)
    {
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            var face = solid.getPolygonsList().get(i);
            for ( int j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidHalfEdge first =
                    face.getBoundariesList().get(j).getBoundaryStartHalfEdge();
                _PolyhedralBoundedSolidHalfEdge he = first;
                do {
                    visitor.visit(first.getStartingVertex().getPosition(),
                        he.getStartingVertex().getPosition(), he.next().getStartingVertex().getPosition());
                    he = he.next();
                } while ( he != first );
            }
        }
    }
}
