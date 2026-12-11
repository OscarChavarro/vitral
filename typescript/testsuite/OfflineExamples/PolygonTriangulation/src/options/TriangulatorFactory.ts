// VSDK classes
import {
    ConformingTriangulator,
    DelaunayTriangulator,
    EarClippingTriangulator,
    GabrielTriangulator,
    MonotoneDecompositionTriangulator,
    OptimizedTriangulator,
    type PolygonTriangulator,
    RefinedTriangulator,
} from "@vitral/base";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";

/**
Triangulation methods that the user can choose, by name.
*/
export class TriangulatorFactory {
    private static readonly METHODS: readonly CommandLineChoice[] = [
        new CommandLineChoice("monotone", 0, "Seidel's monotone decomposition"),
        new CommandLineChoice("earclipping", 1, "Bridges to the holes, and then ear clipping"),
        new CommandLineChoice("delaunay", 2, "Constrained Delaunay triangulation"),
        new CommandLineChoice("conforming", 3, "Splits boundary edges until all triangles are Delaunay"),
        new CommandLineChoice("gabriel", 4, "Splits boundary edges until their diametral circles are empty"),
        new CommandLineChoice("refined", 5, "Splits boundary edges evenly, then Delaunay refinement"),
        new CommandLineChoice("optimized", 6, "refined followed by Lloyd smoothing"),
    ];
    private static readonly DEFAULT_METHOD = 6;

    /**
    The methods, as the choices of the option `--algorithm`
    */
    public static getMethods(): readonly CommandLineChoice[] {
        return TriangulatorFactory.METHODS;
    }

    /** The value of `optimized` */
    public static getDefaultMethod(): number {
        return TriangulatorFactory.DEFAULT_METHOD;
    }

    /**
    The edge length and the triangle count are only used by the methods that
    choose the size of the triangles. The length can be zero: see
    RefinedTriangulator. The result is null if there is no method with that name.
    */
    public static create(name: string, edgeLength: number, triangleCount: number): PolygonTriangulator | null {
        if (name === "monotone") {
            return new MonotoneDecompositionTriangulator();
        }
        if (name === "earclipping") {
            return new EarClippingTriangulator();
        }
        if (name === "delaunay") {
            return new DelaunayTriangulator();
        }
        if (name === "conforming") {
            return new ConformingTriangulator();
        }
        if (name === "gabriel") {
            return new GabrielTriangulator();
        }
        if (name === "refined") {
            return new RefinedTriangulator(edgeLength, triangleCount);
        }
        if (name === "optimized") {
            return new OptimizedTriangulator(edgeLength, triangleCount);
        }
        return null;
    }
}
