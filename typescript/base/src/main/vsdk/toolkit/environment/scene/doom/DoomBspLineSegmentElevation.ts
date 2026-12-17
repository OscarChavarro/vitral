import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { DoomMapMedia } from "../../../media/doom/DoomMapMedia.js";
import type { DoomMap } from "../../geometry/doom/DoomMap.js";
import { DoomLineSideElevation } from "./DoomLineSideElevation.js";

/**
Port of `vsdk.toolkit.environment.scene.doom.DoomBspLineSegmentElevation`.

The elevation of a line segment of the BSP of a map of the Doom engine (DoomBspLineSegment): the wall of the side of
its line that it runs along, seen from the front (DoomLineSideElevation), and the part of it that the line segment has,
its span, from its start to its end, in map units from the start of the side. The other line segments of the same side
cut the wall where the partition lines of the BSP cut the line; those cuts are kept too.

The span is where the vertices of the line segment are, projected on the line: the WAD rounds the vertices where the BSP
cuts a line, so the offset of the record, which places the textures, may differ from it by a map unit.
*/
export class DoomBspLineSegmentElevation {
    /** Two positions nearer than this are the same one, in map units */
    private static readonly SAME_PLACE = 0.5;

    private readonly lineSegment: number;
    private readonly offset: number;
    private readonly side: DoomLineSideElevation;
    private readonly spanStart: number;
    private readonly spanEnd: number;
    private readonly cuts: ArrayList<number>;

    /**
    @param inLineSegment the index of the line segment in DoomMap.getLineSegments()
    */
    public constructor(map: DoomMap, media: DoomMapMedia, inLineSegment: number) {
        const self = DoomBspLineSegmentElevation;
        const seg = map.getLineSegments().get(inLineSegment);
        this.lineSegment = inLineSegment;
        this.offset = seg.getOffset();
        this.side = new DoomLineSideElevation(map, media, seg.getLine(), seg.getSide());
        this.spanStart = self.positionOf(map, seg.getLine(), seg.getSide(), seg.getStartVertex());
        this.spanEnd = self.positionOf(map, seg.getLine(), seg.getSide(), seg.getEndVertex());
        this.cuts = new ArrayList<number>();
        for (let i = 0; i < map.getLineSegments().size(); i++) {
            const other = map.getLineSegments().get(i);
            if (other.getLine() === seg.getLine() && other.getSide() === seg.getSide()) {
                this.addCut(self.positionOf(map, seg.getLine(), seg.getSide(), other.getStartVertex()));
                this.addCut(self.positionOf(map, seg.getLine(), seg.getSide(), other.getEndVertex()));
            }
        }
        this.cuts.sort(null);
    }

    /**
    The distance from the start of a side of a line to a vertex projected on it, inside the side
    */
    private static positionOf(map: DoomMap, line: number, sideOfLine: number, vertex: number): number {
        const l = map.getLines().get(line);
        const start = map.getVertices().get(sideOfLine === 0 ? l.getStartVertex() : l.getEndVertex());
        const end = map.getVertices().get(sideOfLine === 0 ? l.getEndVertex() : l.getStartVertex());
        const point = map.getVertices().get(vertex);
        const alongX = end.x() - start.x();
        const alongY = end.y() - start.y();
        const length = Math.sqrt(alongX * alongX + alongY * alongY);
        if (length <= 0.0) {
            return 0.0;
        }
        const position = ((point.x() - start.x()) * alongX + (point.y() - start.y()) * alongY) / length;
        return position < 0.0 ? 0.0 : position > length ? length : position;
    }

    /**
    Keeps a position strictly inside the side, once
    */
    private addCut(position: number): void {
        const self = DoomBspLineSegmentElevation;
        if (position < self.SAME_PLACE || position > this.side.getLength() - self.SAME_PLACE) {
            return;
        }
        for (let i = 0; i < this.cuts.size(); i++) {
            if (Math.abs(this.cuts.get(i) - position) < self.SAME_PLACE) {
                return;
            }
        }
        this.cuts.add(position);
    }

    /**
    The index of the line segment in DoomMap.getLineSegments()
    */
    public getLineSegment(): number {
        return this.lineSegment;
    }

    /**
    The offset of the record of the line segment: its distance from the start of the side, in map units
    */
    public getOffset(): number {
        return this.offset;
    }

    /**
    The wall of the whole side of the line that the line segment runs along
    */
    public getSide(): DoomLineSideElevation {
        return this.side;
    }

    public getSpanStart(): number {
        return this.spanStart;
    }

    public getSpanEnd(): number {
        return this.spanEnd;
    }

    public getSpanLength(): number {
        return this.spanEnd - this.spanStart;
    }

    /**
    Where the line segments of the side start and end inside it, from its start, in map units, in increasing order
    */
    public getCuts(): ArrayList<number> {
        return this.cuts;
    }
}
