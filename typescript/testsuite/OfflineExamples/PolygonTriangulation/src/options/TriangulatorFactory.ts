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

/**
Triangulation methods that the user can choose, by name.
*/
export class TriangulatorFactory {
    public static readonly DEFAULT_NAME: string = "optimized";

    public static names(): string[] {
        const names: string[] = [];
        names.push("monotone");
        names.push("earclipping");
        names.push("delaunay");
        names.push("conforming");
        names.push("gabriel");
        names.push("refined");
        names.push("optimized");
        return names;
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
