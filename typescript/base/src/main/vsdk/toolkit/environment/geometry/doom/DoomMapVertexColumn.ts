import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import { DoomMap } from "./DoomMap.js";

/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn`.

The vertices of the 3D model of a map of the Doom engine that come from one vertex of its VERTEXES lump. The map is
2.5D: a vertex is only a point (x, y) of the plan, and the walls that meet at it give it one 3D vertex for each
different height of a floor or a ceiling of the sectors around it, all with the same x and y. The column keeps those
heights, from the lowest to the highest one.
*/
export class DoomMapVertexColumn {
    private readonly index: number;
    private readonly position: Vector2Di;
    private readonly heights: number[];

    /**
    @param inIndex the index of the vertex in DoomMap.getVertices()
    @param inPosition where the vertex is in the plan, in map units
    @param inHeights the heights of its 3D vertices, at least one, in any order and maybe repeated
    */
    public constructor(inIndex: number, inPosition: Vector2Di, inHeights: ArrayList<number>) {
        this.index = inIndex;
        this.position = inPosition;
        this.heights = [];
        for (let i = 0; i < inHeights.size(); i++) {
            if (!this.heights.includes(inHeights.get(i))) {
                this.heights.push(inHeights.get(i));
            }
        }
        this.heights.sort((a, b) => a - b);
    }

    /**
    The columns of all the vertices of a map, in their order. A vertex that no line segment uses takes the floor and
    the ceiling of the sector where it is.
    */
    public static columnsOf(map: DoomMap): ArrayList<DoomMapVertexColumn> {
        const count = map.getVertices().size();
        const heights: ArrayList<number>[] = [];
        for (let i = 0; i < count; i++) {
            heights.push(new ArrayList<number>());
        }
        for (let i = 0; i < map.getLineSegments().size(); i++) {
            const segment = map.getLineSegments().get(i);
            const front = map.getLineSegmentFrontSector(i);
            const back = map.getLineSegmentBackSector(i);
            DoomMapVertexColumn.addHeights(map, front, heights[segment.getStartVertex()]!);
            DoomMapVertexColumn.addHeights(map, back, heights[segment.getStartVertex()]!);
            DoomMapVertexColumn.addHeights(map, front, heights[segment.getEndVertex()]!);
            DoomMapVertexColumn.addHeights(map, back, heights[segment.getEndVertex()]!);
        }
        const columns = new ArrayList<DoomMapVertexColumn>();
        for (let i = 0; i < count; i++) {
            const position = map.getVertices().get(i);
            if (heights[i]!.size() === 0 && map.getLeaves().size() > 0) {
                DoomMapVertexColumn.addHeights(map, map.getLeafSector(map.leafAt(position)), heights[i]!);
            }
            if (heights[i]!.size() === 0) {
                heights[i]!.add(0);
            }
            columns.add(new DoomMapVertexColumn(i, position, heights[i]!));
        }
        return columns;
    }

    private static addHeights(map: DoomMap, sector: number, heights: ArrayList<number>): void {
        if (sector === DoomMap.NO_SECTOR) {
            return;
        }
        heights.add(map.getSectors().get(sector).getFloorHeight());
        heights.add(map.getSectors().get(sector).getCeilingHeight());
    }

    public getIndex(): number {
        return this.index;
    }

    public getPosition(): Vector2Di {
        return this.position;
    }

    /**
    The number of 3D vertices of the column
    */
    public getHeightCount(): number {
        return this.heights.length;
    }

    public getHeight(i: number): number {
        return this.heights[i]!;
    }

    public getLowest(): number {
        return this.heights[0]!;
    }

    public getHighest(): number {
        return this.heights[this.heights.length - 1]!;
    }
}
