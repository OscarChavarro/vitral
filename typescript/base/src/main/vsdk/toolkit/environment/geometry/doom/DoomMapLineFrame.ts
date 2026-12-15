import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomMap } from "./DoomMap.js";
import { DoomMapVertexColumn } from "./DoomMapVertexColumn.js";

/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame`.

A line of a map of the Doom engine in its 3D model. A record of the LINEDEFS lump is a segment of the plan between two
vertices, without heights; in 3D it is an upright frame: the segment at each different height of the floor and of the
ceiling of the sectors at its sides, and a vertical line at each of its two ends, from the lowest height to the highest
one. The ends are columns (DoomMapVertexColumn) with the heights of the line, which may be less than those of the
vertex, where other lines meet.
*/
export class DoomMapLineFrame {
    private readonly index: number;
    private readonly start: DoomMapVertexColumn;
    private readonly end: DoomMapVertexColumn;

    /**
    @param inIndex the index of the line in DoomMap.getLines()
    @param inStart the vertex where the line starts, with the heights of the line
    @param inEnd the vertex where the line ends, with the same heights
    */
    public constructor(inIndex: number, inStart: DoomMapVertexColumn, inEnd: DoomMapVertexColumn) {
        this.index = inIndex;
        this.start = inStart;
        this.end = inEnd;
    }

    /**
    The frames of all the lines of a map, in their order. A line without sides is at the height 0.
    */
    public static framesOf(map: DoomMap): ArrayList<DoomMapLineFrame> {
        const frames = new ArrayList<DoomMapLineFrame>();
        for (let i = 0; i < map.getLines().size(); i++) {
            const line = map.getLines().get(i);
            const heights = new ArrayList<number>();
            for (let side = 0; side < 2; side++) {
                const sector = map.getLineSector(i, side);
                if (sector !== DoomMap.NO_SECTOR) {
                    heights.add(map.getSectors().get(sector).getFloorHeight());
                    heights.add(map.getSectors().get(sector).getCeilingHeight());
                }
            }
            if (heights.size() === 0) {
                heights.add(0);
            }
            const startPosition = map.getVertices().get(line.getStartVertex());
            const endPosition = map.getVertices().get(line.getEndVertex());
            frames.add(
                new DoomMapLineFrame(
                    i,
                    new DoomMapVertexColumn(line.getStartVertex(), startPosition, heights),
                    new DoomMapVertexColumn(line.getEndVertex(), endPosition, heights),
                ),
            );
        }
        return frames;
    }

    public getIndex(): number {
        return this.index;
    }

    public getStart(): DoomMapVertexColumn {
        return this.start;
    }

    public getEnd(): DoomMapVertexColumn {
        return this.end;
    }

    /**
    The number of horizontal segments of the frame
    */
    public getHeightCount(): number {
        return this.start.getHeightCount();
    }

    public getHeight(i: number): number {
        return this.start.getHeight(i);
    }
}
