import type { Bounds2Di } from "../../../mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { ConvexWindowPolygonClipper } from "../geometricProcessing/polygonClippers/convexPolygonClipper/ConvexWindowPolygonClipper.js";
import { HomogeneousHalfSpace } from "../geometricProcessing/polygonClippers/convexPolygonClipper/HomogeneousHalfSpace.js";
import { PolygonVertex } from "../geometricProcessing/polygonClippers/convexPolygonClipper/PolygonVertex.js";
import { ScreenPolygon } from "../geometricProcessing/polygonClippers/convexPolygonClipper/ScreenPolygon.js";
import type { DoomBspNode } from "./DoomBspNode.js";

/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomBspPartitionLine`.

The part of the partition line of a node of the BSP (`DoomBspNode`) that is
inside a rectangular window of the XY plane, such as the box of the vertices
of its map (`DoomMap.calculateVertexBounds`): the line through
`partitionOrigin` in the direction of `partitionDirection` is infinite, so it
is drawn only inside the window.

`clip` takes a segment of the line longer than the window, as a polygon of two
vertices that goes and comes back, and clips it with ConvexWindowPolygonClipper
against the four half planes of the window, in homogeneous coordinates
(x, y, 0, 1). The ends of the part are the first and the last vertex of the
result along the direction, so `start` to `end` keeps the direction of the
partition.
*/
export class DoomBspPartitionLine {
    private static readonly MASK =
        ScreenPolygon.attributeBit(PolygonVertex.SX) |
        ScreenPolygon.attributeBit(PolygonVertex.SY) |
        ScreenPolygon.attributeBit(PolygonVertex.SW);

    private readonly start: Vector2Dd;
    private readonly end: Vector2Dd;

    public constructor(inStart: Vector2Dd, inEnd: Vector2Dd) {
        this.start = inStart;
        this.end = inEnd;
    }

    public getStart(): Vector2Dd {
        return this.start;
    }

    public getEnd(): Vector2Dd {
        return this.end;
    }

    /**
    @param node the node whose partition line is clipped
    @param window the rectangle that keeps the part of the line, its sides included
    @return the part of the line inside the window, or null when the line does not touch the window or the node has
    no direction
    */
    /// OWN (return): new object; the caller owns it
    public static clip(node: DoomBspNode, window: Bounds2Di): DoomBspPartitionLine | null {
        const origin = node.getPartitionOrigin();
        const direction = node.getPartitionDirection();
        const length = Math.hypot(direction.x(), direction.y());
        if (length === 0.0) {
            return null;
        }
        const unit = new Vector2Dd(direction.x() / length, direction.y() / length);
        const minimum = window.getMinimum();
        const maximum = window.getMaximum();
        // Every point of the window projects on the line nearer to the origin than this
        const reach =
            Math.hypot((minimum.x() + maximum.x()) / 2.0 - origin.x(), (minimum.y() + maximum.y()) / 2.0 - origin.y()) +
            Math.hypot(maximum.x() - minimum.x(), maximum.y() - minimum.y()) +
            1.0;

        const ends = [
            DoomBspPartitionLine.vertexAt(origin.x() - reach * unit.x(), origin.y() - reach * unit.y()),
            DoomBspPartitionLine.vertexAt(origin.x() + reach * unit.x(), origin.y() + reach * unit.y()),
        ];
        const sides = [
            new HomogeneousHalfSpace(-1.0, 0.0, 0.0, minimum.x()),
            new HomogeneousHalfSpace(1.0, 0.0, 0.0, -maximum.x()),
            new HomogeneousHalfSpace(0.0, -1.0, 0.0, minimum.y()),
            new HomogeneousHalfSpace(0.0, 1.0, 0.0, -maximum.y()),
        ];
        const clipped = ConvexWindowPolygonClipper.clipToHalfSpaces(
            new ScreenPolygon(2, DoomBspPartitionLine.MASK, ends),
            sides,
            sides.length,
        );
        if (clipped.getNumberOfVertices() === 0) {
            return null;
        }

        let first: Vector2Dd | null = null;
        let last: Vector2Dd | null = null;
        let firstDistance = Number.POSITIVE_INFINITY;
        let lastDistance = Number.NEGATIVE_INFINITY;
        for (let i = 0; i < clipped.getNumberOfVertices(); i++) {
            const vertex = clipped.getVertex(i);
            const point = new Vector2Dd(vertex.getSx() / vertex.getSw(), vertex.getSy() / vertex.getSw());
            const distance = (point.x() - origin.x()) * unit.x() + (point.y() - origin.y()) * unit.y();
            if (distance < firstDistance) {
                firstDistance = distance;
                first = point;
            }
            if (distance > lastDistance) {
                lastDistance = distance;
                last = point;
            }
        }
        return new DoomBspPartitionLine(first!, last!);
    }

    private static vertexAt(x: number, y: number): PolygonVertex {
        return new PolygonVertex(x, y, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
    }
}
