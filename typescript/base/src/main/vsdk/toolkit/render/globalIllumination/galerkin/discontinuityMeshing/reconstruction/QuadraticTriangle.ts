import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";

/**
A triangle of the local mesh of a patch with a quadratic radiance: values at
its 3 vertices and at the midpoints of its 3 edges (the midpoint of the edge
from vertex i to vertex i + 1 is node 3 + i), interpolated with the
quadratic Lagrange basis in barycentric coordinates. Immutable.
*/
export class QuadraticTriangle {
    private static readonly NUMBER_OF_NODES = 6;

    private readonly vertex: Vector2Dd[];
    private readonly node: ColorRgb[];
    private readonly doubleArea: number;

    /**
    @param a, b, c the vertices in the frame of the patch, counter clockwise
    @param valuesRef the 6 node values: the vertices, then the edge midpoints
    */
    /// BORROW: `valuesRef`: valid during the call
    public constructor(a: Vector2Dd, b: Vector2Dd, c: Vector2Dd, valuesRef: readonly ColorRgb[]) {
        this.doubleArea = (b.x() - a.x()) * (c.y() - a.y()) - (c.x() - a.x()) * (b.y() - a.y());
        this.vertex = [new Vector2Dd(a), new Vector2Dd(b), new Vector2Dd(c)];
        this.node = [];
        for (let i = 0; i < QuadraticTriangle.NUMBER_OF_NODES; i++) {
            this.node.push(valuesRef[i]!);
        }
    }

    public getVertex(i: number): Vector2Dd {
        return this.vertex[i]!;
    }

    /** The barycentric coordinates of the point; returns the smallest one (negative outside) */
    /// BORROW: `lambdaRef`: valid during the call
    public barycentric(point: Vector2Dd, lambdaRef: number[]): number {
        if (this.doubleArea <= 0.0) {
            lambdaRef[0] = lambdaRef[1] = lambdaRef[2] = 1.0 / 3.0;
            return -1.0;
        }
        let smallest = 1.0;
        for (let i = 0; i < 3; i++) {
            const p = this.vertex[(i + 1) % 3]!;
            const q = this.vertex[(i + 2) % 3]!;
            lambdaRef[i] =
                ((q.x() - p.x()) * (point.y() - p.y()) - (point.x() - p.x()) * (q.y() - p.y())) / this.doubleArea;
            if (lambdaRef[i]! < smallest) {
                smallest = lambdaRef[i]!;
            }
        }
        return smallest;
    }

    /** The interpolated radiance at the barycentric coordinates, clamped to zero below */
    /// BORROW: `lambdaRef`: valid during the call
    public valueAt(lambdaRef: readonly number[]): ColorRgb {
        let value = new ColorRgb(0.0, 0.0, 0.0);
        for (let i = 0; i < 3; i++) {
            value = value.addScaled(lambdaRef[i]! * (2.0 * lambdaRef[i]! - 1.0), this.node[i]!);
            value = value.addScaled(4.0 * lambdaRef[i]! * lambdaRef[(i + 1) % 3]!, this.node[3 + i]!);
        }
        return new ColorRgb(
            value.getR() > 0.0 ? value.getR() : 0.0,
            value.getG() > 0.0 ? value.getG() : 0.0,
            value.getB() > 0.0 ? value.getB() : 0.0,
        );
    }
}
