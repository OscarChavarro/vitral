package options;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.centroidalVoronoi.OptimizedTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.conforming.ConformingTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunay.DelaunayTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement.RefinedTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.earClipping.EarClippingTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.gabriel.GabrielTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition.MonotoneDecompositionTriangulator;

/**
Triangulation methods that the user can choose, by name.
*/
public class TriangulatorFactory
{
    public static final String DEFAULT_NAME = "optimized";

    public static ArrayList<String> names()
    {
        ArrayList<String> names = new ArrayList<>();
        names.add("monotone");
        names.add("earclipping");
        names.add("delaunay");
        names.add("conforming");
        names.add("gabriel");
        names.add("refined");
        names.add("optimized");
        return names;
    }

    /**
    The edge length and the triangle count are only used by the methods that
    choose the size of the triangles. The length can be zero: see
    RefinedTriangulator. The result is null if there is no method with that name.
    */
    public static PolygonTriangulator create(String name, double edgeLength, int triangleCount)
    {
        if ( name.equals("monotone") ) {
            return new MonotoneDecompositionTriangulator();
        }
        if ( name.equals("earclipping") ) {
            return new EarClippingTriangulator();
        }
        if ( name.equals("delaunay") ) {
            return new DelaunayTriangulator();
        }
        if ( name.equals("conforming") ) {
            return new ConformingTriangulator();
        }
        if ( name.equals("gabriel") ) {
            return new GabrielTriangulator();
        }
        if ( name.equals("refined") ) {
            return new RefinedTriangulator(edgeLength, triangleCount);
        }
        if ( name.equals("optimized") ) {
            return new OptimizedTriangulator(edgeLength, triangleCount);
        }
        return null;
    }
}
