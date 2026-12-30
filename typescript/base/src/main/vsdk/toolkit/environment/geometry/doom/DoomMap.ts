import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Bounds2Di } from "../../../mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import type { DoomBspLeaf } from "./DoomBspLeaf.js";
import type { DoomBspLineSegment } from "./DoomBspLineSegment.js";
import { DoomBspNode } from "./DoomBspNode.js";
import type { DoomLine } from "./DoomLine.js";
import type { DoomLineBlockGrid } from "./DoomLineBlockGrid.js";
import type { DoomLineSide } from "./DoomLineSide.js";
import type { DoomSector } from "./DoomSector.js";
import type { DoomSectorReachRejectionTable } from "./DoomSectorReachRejectionTable.js";
import type { DoomSkyBackground } from "./DoomSkyBackground.js";

/**
The 3D world of a map of the Doom engine, as its lumps describe it: walls,
floors, ceilings and sky, and the structures over them (sectors, BSP, grid
of blocks of lines, table of sight between sectors). Things are not part of
it.

Elements refer to each other by their index in the lists of the map. Values
are those of the WAD: map units, 16 bit binary angles, names of textures
and flats.

C++ copies the lists it is given; so does the TypeScript constructor. The
elements are immutable and are shared.
*/
export class DoomMap {
    // The index of no sector
    public static readonly NO_SECTOR = -1;

    private readonly name: string;
    private readonly skyBackground: DoomSkyBackground;
    private readonly vertices: ArrayList<Vector2Di>;
    private readonly sectors: ArrayList<DoomSector>;
    private readonly lineSides: ArrayList<DoomLineSide>;
    private readonly lines: ArrayList<DoomLine>;
    private readonly lineSegments: ArrayList<DoomBspLineSegment>;
    private readonly leaves: ArrayList<DoomBspLeaf>;
    private readonly nodes: ArrayList<DoomBspNode>;
    private readonly lineBlockGrid: DoomLineBlockGrid;
    private readonly sectorReachRejectionTable: DoomSectorReachRejectionTable;

    public constructor(
        inName: string,
        inSkyBackground: DoomSkyBackground,
        inVertices: ArrayList<Vector2Di>,
        inSectors: ArrayList<DoomSector>,
        inLineSides: ArrayList<DoomLineSide>,
        inLines: ArrayList<DoomLine>,
        inLineSegments: ArrayList<DoomBspLineSegment>,
        inLeaves: ArrayList<DoomBspLeaf>,
        inNodes: ArrayList<DoomBspNode>,
        inLineBlockGrid: DoomLineBlockGrid,
        inSectorReachRejectionTable: DoomSectorReachRejectionTable,
    ) {
        this.name = inName;
        this.skyBackground = inSkyBackground;
        this.vertices = new ArrayList<Vector2Di>(inVertices);
        this.sectors = new ArrayList<DoomSector>(inSectors);
        this.lineSides = new ArrayList<DoomLineSide>(inLineSides);
        this.lines = new ArrayList<DoomLine>(inLines);
        this.lineSegments = new ArrayList<DoomBspLineSegment>(inLineSegments);
        this.leaves = new ArrayList<DoomBspLeaf>(inLeaves);
        this.nodes = new ArrayList<DoomBspNode>(inNodes);
        this.lineBlockGrid = inLineBlockGrid;
        this.sectorReachRejectionTable = inSectorReachRejectionTable;
    }

    /**
    The name of the marker lump of the map, such as E1M1 or MAP01
    */
    public getName(): string {
        return this.name;
    }

    public getSkyBackground(): DoomSkyBackground {
        return this.skyBackground;
    }

    public getVertices(): ArrayList<Vector2Di> {
        return this.vertices;
    }

    /**
    The smallest box that holds all the vertices of the map, or an empty box at the origin for a map without vertices
    */
    public calculateVertexBounds(): Bounds2Di {
        if (this.vertices.isEmpty()) {
            return new Bounds2Di();
        }
        let minimumX = this.vertices.get(0).x();
        let minimumY = this.vertices.get(0).y();
        let maximumX = minimumX;
        let maximumY = minimumY;
        for (let i = 1; i < this.vertices.size(); i++) {
            const vertex = this.vertices.get(i);
            minimumX = Math.min(minimumX, vertex.x());
            minimumY = Math.min(minimumY, vertex.y());
            maximumX = Math.max(maximumX, vertex.x());
            maximumY = Math.max(maximumY, vertex.y());
        }
        return new Bounds2Di(new Vector2Di(minimumX, minimumY), new Vector2Di(maximumX, maximumY));
    }

    public getSectors(): ArrayList<DoomSector> {
        return this.sectors;
    }

    public getLineSides(): ArrayList<DoomLineSide> {
        return this.lineSides;
    }

    public getLines(): ArrayList<DoomLine> {
        return this.lines;
    }

    public getLineSegments(): ArrayList<DoomBspLineSegment> {
        return this.lineSegments;
    }

    public getLeaves(): ArrayList<DoomBspLeaf> {
        return this.leaves;
    }

    public getNodes(): ArrayList<DoomBspNode> {
        return this.nodes;
    }

    public getLineBlockGrid(): DoomLineBlockGrid {
        return this.lineBlockGrid;
    }

    public getSectorReachRejectionTable(): DoomSectorReachRejectionTable {
        return this.sectorReachRejectionTable;
    }

    /**
    The sector of the front side (0) or of the back side (1) of a line, or NO_SECTOR when it has not that side
    */
    public getLineSector(line: number, side: number): number {
        const l = this.lines.get(line);
        return l.hasSide(side) ? this.lineSides.get(l.getSide(side)).getSector() : DoomMap.NO_SECTOR;
    }

    /**
    The sector in front of a line segment: the one of the side of its line that it runs along
    */
    public getLineSegmentFrontSector(lineSegment: number): number {
        const s = this.lineSegments.get(lineSegment);
        return this.getLineSector(s.getLine(), s.getSide());
    }

    /**
    The sector behind a line segment, or NO_SECTOR when its line has no side there
    */
    public getLineSegmentBackSector(lineSegment: number): number {
        const s = this.lineSegments.get(lineSegment);
        return this.getLineSector(s.getLine(), s.getSide() ^ 1);
    }

    /**
    The sector of a leaf: the front sector of its first line segment
    */
    public getLeafSector(leaf: number): number {
        return this.getLineSegmentFrontSector(this.leaves.get(leaf).getFirstLineSegment());
    }

    /**
    The leaf whose line segments have a line segment, or -1 when no leaf has it
    */
    public getLineSegmentLeaf(lineSegment: number): number {
        for (let i = 0; i < this.leaves.size(); i++) {
            const leaf = this.leaves.get(i);
            if (
                lineSegment >= leaf.getFirstLineSegment() &&
                lineSegment < leaf.getFirstLineSegment() + leaf.getLineSegmentCount()
            ) {
                return i;
            }
        }
        return -1;
    }

    /**
    The line segment of a side of a line at a point of the plan: of the line segments that run along that side, the one
    whose ends hold the projection of the point on the line, or the nearest one to it, since the BSP rounds the vertices
    where it cuts a line
    @param line the index of the line in getLines()
    @param side the front side (0) or the back side (1) of the line
    @return the index of the line segment in getLineSegments(), or -1 when the side has none
    */
    public findLineSegment(line: number, side: number, x: number, y: number): number {
        const l = this.lines.get(line);
        const start = this.vertices.get(l.getStartVertex());
        const alongX = this.vertices.get(l.getEndVertex()).x() - start.x();
        const alongY = this.vertices.get(l.getEndVertex()).y() - start.y();
        const point = (x - start.x()) * alongX + (y - start.y()) * alongY;
        let found = -1;
        let nearest = Number.MAX_VALUE;
        for (let i = 0; i < this.lineSegments.size(); i++) {
            const s = this.lineSegments.get(i);
            if (s.getLine() !== line || s.getSide() !== side) {
                continue;
            }
            const a = this.vertices.get(s.getStartVertex());
            const b = this.vertices.get(s.getEndVertex());
            const first = (a.x() - start.x()) * alongX + (a.y() - start.y()) * alongY;
            const second = (b.x() - start.x()) * alongX + (b.y() - start.y()) * alongY;
            const low = Math.min(first, second);
            const high = Math.max(first, second);
            const distance = point < low ? low - point : point > high ? point - high : 0.0;
            if (distance < nearest) {
                nearest = distance;
                found = i;
            }
        }
        return found;
    }

    /**
    The leaf that holds a point, found by walking the BSP from its root.
    A point on a partition line goes to the left child.
    */
    public leafAt(point: Vector2Di): number {
        // A map with a single leaf has no nodes
        if (this.nodes.size() === 0) {
            return 0;
        }
        let child = this.nodes.size() - 1;
        while (!DoomBspNode.isLeaf(child)) {
            const node = this.nodes.get(child);
            const relative = point.subtract(node.getPartitionOrigin());
            const direction = node.getPartitionDirection();
            // The sign of the cross product of the direction and the relative point (C++ computes it in
            // long long: both products are exact in a number below 2^53, which the 16 bit map coordinates keep)
            const cross = direction.x() * relative.y() - direction.y() * relative.x();
            child = node.getChild(cross < 0 ? 0 : 1);
        }
        return DoomBspNode.indexOf(child);
    }
}
