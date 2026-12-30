import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspTree } from "./DoomBspTree.js";
import type { DoomMap } from "./DoomMap.js";

/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomBspLeafBoundary`.

The boundary of a leaf of the BSP of a map (DoomBspLeaf, a sub sector): the
edges of its convex polygon (DoomBspLeafPolygons), counterclockwise seen from
above, each one a wall or an opening.

A wall is an edge on the line of one of the line segments of the leaf. An
opening is an edge where the leaf touches another leaf without a wall, which
the SSECTORS and SEGS lumps do not store: it comes from a cut of the BSP, and
lies on the partition line of a node above the leaf. Each opening names the
nearest of those nodes, or none (DoomBspTree.NO_NODE) for an edge of the box
of the vertices of the map that no node cut. An edge on the line of a line
segment is a wall also when it lies on a partition line, as the node builders
take the lines of the segs as partition lines.
*/
export class DoomBspLeafBoundary {
    /** What getEdgeLineSegment gives for an opening */
    public static readonly NO_LINE_SEGMENT = -1;
    /** Distance, in map units, under which a corner is on a line: the corners of the polygons are rounded */
    public static readonly ON_LINE = 0.01;

    private readonly leaf: number;
    private readonly corners: Vector2Dd[];
    private readonly lineSegments: number[];
    private readonly partitionNodes: number[];

    /**
    @param map the map of the leaf
    @param tree the nodes of the map as a tree
    @param polygon the polygon of the leaf (DoomBspLeafPolygons.getPolygon), empty for a leaf without area
    @param inLeaf the index of the leaf in DoomMap.getLeaves()
    */
    public constructor(map: DoomMap, tree: DoomBspTree, polygon: ArrayList<Vector2Dd>, inLeaf: number) {
        this.leaf = inLeaf;
        this.corners = polygon.toArray();
        this.lineSegments = [];
        this.partitionNodes = [];
        for (let i = 0; i < this.corners.length; i++) {
            const start = this.corners[i]!;
            const end = this.corners[(i + 1) % this.corners.length]!;
            const lineSegment = this.findLineSegment(map, start, end);
            this.lineSegments.push(lineSegment);
            this.partitionNodes.push(
                lineSegment === DoomBspLeafBoundary.NO_LINE_SEGMENT
                    ? this.findPartitionNode(tree, start, end)
                    : DoomBspTree.NO_NODE,
            );
        }
    }

    public getLeaf(): number {
        return this.leaf;
    }

    public getEdgeCount(): number {
        return this.corners.length;
    }

    public getEdgeStart(edge: number): Vector2Dd {
        return this.corners[edge]!;
    }

    public getEdgeEnd(edge: number): Vector2Dd {
        return this.corners[(edge + 1) % this.corners.length]!;
    }

    public isWall(edge: number): boolean {
        return this.lineSegments[edge] !== DoomBspLeafBoundary.NO_LINE_SEGMENT;
    }

    /**
    The line segment on whose line a wall lies, an index in DoomMap.getLineSegments(), or NO_LINE_SEGMENT for an opening
    */
    public getEdgeLineSegment(edge: number): number {
        return this.lineSegments[edge]!;
    }

    /**
    The nearest node above the leaf on whose partition line an opening lies, or DoomBspTree.NO_NODE for a wall or an
    edge of the box of the map
    */
    public getEdgePartitionNode(edge: number): number {
        return this.partitionNodes[edge]!;
    }

    /**
    The mean of the corners of the polygon, which is inside it, or the origin for a leaf without area
    */
    public getCenter(): Vector2Dd {
        if (this.corners.length === 0) {
            return new Vector2Dd(0.0, 0.0);
        }
        let x = 0.0;
        let y = 0.0;
        for (const corner of this.corners) {
            x += corner.x();
            y += corner.y();
        }
        return new Vector2Dd(x / this.corners.length, y / this.corners.length);
    }

    private findLineSegment(map: DoomMap, start: Vector2Dd, end: Vector2Dd): number {
        const l = map.getLeaves().get(this.leaf);
        for (let i = 0; i < l.getLineSegmentCount(); i++) {
            const index = l.getFirstLineSegment() + i;
            if (index >= map.getLineSegments().size()) {
                break;
            }
            const seg = map.getLineSegments().get(index);
            const origin = map.getVertices().get(seg.getStartVertex());
            const direction = map.getVertices().get(seg.getEndVertex()).subtract(origin);
            if (
                DoomBspLeafBoundary.isOnLine(start, origin, direction) &&
                DoomBspLeafBoundary.isOnLine(end, origin, direction)
            ) {
                return index;
            }
        }
        return DoomBspLeafBoundary.NO_LINE_SEGMENT;
    }

    private findPartitionNode(tree: DoomBspTree, start: Vector2Dd, end: Vector2Dd): number {
        let node = tree.getLeafParent(this.leaf);
        for (let steps = 0; node !== DoomBspTree.NO_NODE && steps <= tree.getNumberOfNodes(); steps++) {
            const n = tree.getNode(node);
            if (
                DoomBspLeafBoundary.isOnLine(start, n.getPartitionOrigin(), n.getPartitionDirection()) &&
                DoomBspLeafBoundary.isOnLine(end, n.getPartitionOrigin(), n.getPartitionDirection())
            ) {
                return node;
            }
            node = tree.getParent(node);
        }
        return DoomBspTree.NO_NODE;
    }

    private static isOnLine(point: Vector2Dd, origin: Vector2Di, direction: Vector2Di): boolean {
        const length = Math.sqrt(direction.x() * direction.x() + direction.y() * direction.y());
        if (length === 0.0) {
            return false;
        }
        const cross = direction.x() * (point.y() - origin.y()) - direction.y() * (point.x() - origin.x());
        return Math.abs(cross) / length <= DoomBspLeafBoundary.ON_LINE;
    }
}
