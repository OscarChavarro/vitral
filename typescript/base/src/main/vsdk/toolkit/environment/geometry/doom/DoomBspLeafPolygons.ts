import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Bounds2Di } from "../../../mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspNode } from "./DoomBspNode.js";
import type { DoomMap } from "./DoomMap.js";

/**
The floor of each leaf of a map, as a convex polygon in map units: the
region the BSP gives to the leaf (the bounds of the vertices of the map,
cut on the way from the root by the partition line of each node), cut by the
line of each of its line segments, whose right side faces the leaf.

The vertices go counterclockwise seen from above. A leaf that the cuts
leave without area has an empty polygon.

The WAD does not store these polygons: the engine draws floors and ceilings
column by column, and a polygon is what a mesh needs.

C++ passes and returns the polygons by value; TypeScript copies the lists
where C++ copies them, so that no two leaves share a list.
*/
export class DoomBspLeafPolygons {
    // Distance, in map units, under which a point is on a line
    public static readonly ON_LINE = 0.001;

    private readonly polygons: ArrayList<ArrayList<Vector2Dd>>;

    public constructor(map: DoomMap) {
        this.polygons = new ArrayList<ArrayList<Vector2Dd>>();
        const vertices = map.getVertices();
        for (let i = 0; i < map.getLeaves().size(); i++) {
            this.polygons.add(new ArrayList<Vector2Dd>());
        }
        if (vertices.size() === 0 || map.getLeaves().size() === 0) {
            return;
        }
        let minimum = vertices.get(0);
        let maximum = vertices.get(0);
        for (let i = 1; i < vertices.size(); i++) {
            const vertex = vertices.get(i);
            minimum = new Vector2Di(
                vertex.x() < minimum.x() ? vertex.x() : minimum.x(),
                vertex.y() < minimum.y() ? vertex.y() : minimum.y(),
            );
            maximum = new Vector2Di(
                vertex.x() > maximum.x() ? vertex.x() : maximum.x(),
                vertex.y() > maximum.y() ? vertex.y() : maximum.y(),
            );
        }
        const bounds = DoomBspLeafPolygons.boxPolygon(new Bounds2Di(minimum, maximum));
        // A map with a single leaf has no nodes
        if (map.getNodes().size() === 0) {
            this.cutLeaf(map, 0, bounds);
            return;
        }
        this.cutNode(map, map.getNodes().size() - 1, bounds);
    }

    public getPolygonCount(): number {
        return this.polygons.size();
    }

    /**
    The polygon of a leaf: an index in DoomMap.getLeaves()
    */
    public getPolygon(leaf: number): ArrayList<Vector2Dd> {
        return this.polygons.get(leaf);
    }

    /**
    Gives each side of the node its part of the region, down to the leaves.
    The boxes of the node do not cut it: they hold the segs of each side, not its
    region.
    */
    private cutNode(map: DoomMap, child: number, region: ArrayList<Vector2Dd>): void {
        if (DoomBspNode.isLeaf(child)) {
            this.cutLeaf(map, DoomBspNode.indexOf(child), region);
            return;
        }
        if (child >= map.getNodes().size()) {
            return;
        }
        const node = map.getNodes().get(child);
        const origin = new Vector2Dd(node.getPartitionOrigin().x(), node.getPartitionOrigin().y());
        const direction = new Vector2Dd(node.getPartitionDirection().x(), node.getPartitionDirection().y());
        // The right side (0) is where the cross product of the direction and the point is negative
        this.cutNode(map, node.getRightChild(), DoomBspLeafPolygons.cut(region, origin, direction));
        this.cutNode(map, node.getLeftChild(), DoomBspLeafPolygons.cut(region, origin, direction.multiply(-1.0)));
    }

    private cutLeaf(map: DoomMap, leafIndex: number, region: ArrayList<Vector2Dd>): void {
        if (leafIndex >= this.polygons.size()) {
            return;
        }
        const leaf = map.getLeaves().get(leafIndex);
        let polygon = new ArrayList<Vector2Dd>(region);
        for (let i = 0; i < leaf.getLineSegmentCount() && polygon.size() >= 3; i++) {
            const index = leaf.getFirstLineSegment() + i;
            if (index >= map.getLineSegments().size()) {
                break;
            }
            const seg = map.getLineSegments().get(index);
            const start = map.getVertices().get(seg.getStartVertex());
            const end = map.getVertices().get(seg.getEndVertex());
            const origin = new Vector2Dd(start.x(), start.y());
            polygon = DoomBspLeafPolygons.cut(polygon, origin, new Vector2Dd(end.x(), end.y()).subtract(origin));
        }
        this.polygons.set(leafIndex, polygon.size() >= 3 ? polygon : new ArrayList<Vector2Dd>());
    }

    /**
    The part of the polygon on the right side of the line (Sutherland-Hodgman)
    */
    private static cut(polygon: ArrayList<Vector2Dd>, origin: Vector2Dd, direction: Vector2Dd): ArrayList<Vector2Dd> {
        const result = new ArrayList<Vector2Dd>();
        const length = direction.length();
        if (length === 0.0 || polygon.size() < 3) {
            return new ArrayList<Vector2Dd>(polygon);
        }
        // The signed distance of each vertex to the line: positive on the left side
        const distances = new ArrayList<number>();
        for (let i = 0; i < polygon.size(); i++) {
            const relative = polygon.get(i).subtract(origin);
            const distance = (direction.x() * relative.y() - direction.y() * relative.x()) / length;
            distances.add(Math.abs(distance) < DoomBspLeafPolygons.ON_LINE ? 0.0 : distance);
        }
        for (let i = 0; i < polygon.size(); i++) {
            const next = (i + 1) % polygon.size();
            const here = distances.get(i);
            const there = distances.get(next);
            if (here <= 0.0) {
                result.add(polygon.get(i));
            }
            if ((here < 0.0 && there > 0.0) || (here > 0.0 && there < 0.0)) {
                const t = here / (here - there);
                result.add(polygon.get(i).add(polygon.get(next).subtract(polygon.get(i)).multiply(t)));
            }
        }
        return result.size() >= 3 ? result : new ArrayList<Vector2Dd>();
    }

    private static boxPolygon(box: Bounds2Di): ArrayList<Vector2Dd> {
        const polygon = new ArrayList<Vector2Dd>();
        polygon.add(new Vector2Dd(box.getMinimum().x(), box.getMinimum().y()));
        polygon.add(new Vector2Dd(box.getMaximum().x(), box.getMinimum().y()));
        polygon.add(new Vector2Dd(box.getMaximum().x(), box.getMaximum().y()));
        polygon.add(new Vector2Dd(box.getMinimum().x(), box.getMaximum().y()));
        return polygon;
    }
}
