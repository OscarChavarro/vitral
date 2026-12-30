import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _BoundaryEdge } from "./_BoundaryEdge.js";

/**
Edges and vertices that a mesh must have inside of its domain, besides its boundary: the parts
of the constraint segments that are not on the boundary, and the constraint points.
*/
export class _InteriorConstraints {
    private readonly edges: readonly _BoundaryEdge[];
    private readonly points: readonly Vector2Dd[];

    /** Without arguments, there are no constraints. */
    public constructor(edges: readonly _BoundaryEdge[] = [], points: readonly Vector2Dd[] = []) {
        this.edges = [...edges];
        this.points = [...points];
    }

    public getEdges(): readonly _BoundaryEdge[] {
        return this.edges;
    }

    public getPoints(): readonly Vector2Dd[] {
        return this.points;
    }

    public isEmpty(): boolean {
        return this.edges.length === 0 && this.points.length === 0;
    }
}
