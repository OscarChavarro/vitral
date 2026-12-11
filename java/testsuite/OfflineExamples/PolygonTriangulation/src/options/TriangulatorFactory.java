package options;

import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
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
    private static final CommandLineChoice[] METHODS = {
        new CommandLineChoice("monotone", 0, "Seidel's monotone decomposition"),
        new CommandLineChoice("earclipping", 1, "Bridges to the holes, and then ear clipping"),
        new CommandLineChoice("delaunay", 2, "Constrained Delaunay triangulation"),
        new CommandLineChoice("conforming", 3, "Splits boundary edges until all triangles are Delaunay"),
        new CommandLineChoice("gabriel", 4, "Splits boundary edges until their diametral circles are empty"),
        new CommandLineChoice("refined", 5, "Splits boundary edges evenly, then Delaunay refinement"),
        new CommandLineChoice("optimized", 6, "refined followed by Lloyd smoothing")
    };
    private static final int DEFAULT_METHOD = 6;

    /**
    The methods, as the choices of the option `--algorithm`
    */
    public static CommandLineChoice[] getMethods()
    {
        return METHODS.clone();
    }

    /**
    The value of `optimized`
    */
    public static int getDefaultMethod()
    {
        return DEFAULT_METHOD;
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
