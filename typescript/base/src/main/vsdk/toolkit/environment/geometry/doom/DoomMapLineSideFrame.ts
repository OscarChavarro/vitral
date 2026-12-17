import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { DoomMap } from "./DoomMap.js";
import { DoomMapLineFrame } from "./DoomMapLineFrame.js";
import { DoomMapVertexColumn } from "./DoomMapVertexColumn.js";

/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomMapLineSideFrame`.

An oriented edge of a map of the Doom engine in its 3D model: one side of a line (a record of the SIDEDEFS lump), run in
the direction that leaves its sector at the right. A line is a segment between two vertices; as the boundary of the
sectors beside it, it has one edge for each one, as the two half edges of a boundary representation: the front side runs
from the start to the end of the line, and the back side from the end to the start.

The frame of the edge (DoomMapLineFrame) starts and ends in the order of the edge, and has only the heights of the floor
and of the ceiling of its sector.
*/
export class DoomMapLineSideFrame {
    private readonly lineSide: number;
    private readonly sector: number;
    private readonly frame: DoomMapLineFrame;

    /**
    @param inLineSide the index of the side in DoomMap.getLineSides()
    @param inSector the index of its sector in DoomMap.getSectors()
    @param inFrame the frame of its line, in the direction of the edge
    */
    public constructor(inLineSide: number, inSector: number, inFrame: DoomMapLineFrame) {
        this.lineSide = inLineSide;
        this.sector = inSector;
        this.frame = inFrame;
    }

    /**
    The edges of all the lines of a map, in the order of the lines, the front one first. A WAD may save room with a side
    that several lines share: it has an edge in each one of them.
    */
    public static framesOf(map: DoomMap): ArrayList<DoomMapLineSideFrame> {
        const frames = new ArrayList<DoomMapLineSideFrame>();
        for (let i = 0; i < map.getLines().size(); i++) {
            const line = map.getLines().get(i);
            for (let side = 0; side < 2; side++) {
                if (!line.hasSide(side)) {
                    continue;
                }
                const sector = map.getLineSector(i, side);
                const start = side === 0 ? line.getStartVertex() : line.getEndVertex();
                const end = side === 0 ? line.getEndVertex() : line.getStartVertex();
                const heights = new ArrayList<number>();
                heights.add(map.getSectors().get(sector).getFloorHeight());
                heights.add(map.getSectors().get(sector).getCeilingHeight());
                const frame = new DoomMapLineFrame(
                    i,
                    new DoomMapVertexColumn(start, map.getVertices().get(start), heights),
                    new DoomMapVertexColumn(end, map.getVertices().get(end), heights),
                );
                frames.add(new DoomMapLineSideFrame(line.getSide(side), sector, frame));
            }
        }
        return frames;
    }

    /**
    The oriented edge of a line segment (DoomBspLineSegment): the part of the edge of the side of its line that it runs
    along, from its start to its end vertex, which has the sector of that side at its right
    @param lineSegment the index of the line segment in DoomMap.getLineSegments()
    */
    public static ofLineSegment(map: DoomMap, lineSegment: number): DoomMapLineSideFrame {
        const seg = map.getLineSegments().get(lineSegment);
        const sector = map.getLineSegmentFrontSector(lineSegment);
        const heights = new ArrayList<number>();
        heights.add(map.getSectors().get(sector).getFloorHeight());
        heights.add(map.getSectors().get(sector).getCeilingHeight());
        return new DoomMapLineSideFrame(
            map.getLines().get(seg.getLine()).getSide(seg.getSide()),
            sector,
            new DoomMapLineFrame(
                seg.getLine(),
                new DoomMapVertexColumn(seg.getStartVertex(), map.getVertices().get(seg.getStartVertex()), heights),
                new DoomMapVertexColumn(seg.getEndVertex(), map.getVertices().get(seg.getEndVertex()), heights),
            ),
        );
    }

    /**
    The oriented edges of all the line segments of a map, in their order
    */
    public static framesOfLineSegments(map: DoomMap): ArrayList<DoomMapLineSideFrame> {
        const frames = new ArrayList<DoomMapLineSideFrame>();
        for (let i = 0; i < map.getLineSegments().size(); i++) {
            frames.add(DoomMapLineSideFrame.ofLineSegment(map, i));
        }
        return frames;
    }

    public getLineSide(): number {
        return this.lineSide;
    }

    public getSector(): number {
        return this.sector;
    }

    public getFrame(): DoomMapLineFrame {
        return this.frame;
    }
}
