import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspLeafPolygons } from "./DoomBspLeafPolygons.js";
import type { DoomMap } from "./DoomMap.js";
import { DoomMapLineFrame } from "./DoomMapLineFrame.js";
import { DoomMapVertexColumn } from "./DoomMapVertexColumn.js";
import type { DoomSector } from "./DoomSector.js";

/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomSectorReachPair`.

An ordered pair of different sectors of a map of the Doom engine, a cell of
the matrix of its REJECT lump (DoomSectorReachRejectionTable): the sector
where a monster is (from, the row) and the sector of its target (to, the
column), with what the matrix says of them and where each sector is.

The place of a sector is its center, the centroid of the area of its sub
sectors (the convex polygons of DoomBspLeafPolygons), at the middle of the
height between its floor and its ceiling; a sector without area has the mean
of the ends of its lines instead. The sight line is the segment between both
centers, as a frame of one height at each end (DoomMapLineFrame) whose ends
have the indexes of the sectors, so that it is drawn as a line of the map
with their numbers.
*/
export class DoomSectorReachPair {
    private readonly from: number;
    private readonly to: number;
    private readonly covered: boolean;
    private readonly rejected: boolean;
    private readonly fromCenter: Vector2Dd;
    private readonly toCenter: Vector2Dd;
    private readonly fromHeight: number;
    private readonly toHeight: number;

    /**
    PRE: isValid(map, from, to)
    @param inFrom the index of the sector where the monster is, among the sectors of the map
    @param inTo the index of the sector of its target
    */
    public constructor(map: DoomMap, inFrom: number, inTo: number) {
        const table = map.getSectorReachRejectionTable();
        const polygons = new DoomBspLeafPolygons(map);
        this.from = inFrom;
        this.to = inTo;
        this.covered = table.getSectorCount() === map.getSectors().size() && table.covers(this.from, this.to);
        this.rejected = this.covered && table.isRejected(this.from, this.to);
        this.fromCenter = DoomSectorReachPair.calculateSectorCenter(map, polygons, this.from);
        this.toCenter = DoomSectorReachPair.calculateSectorCenter(map, polygons, this.to);
        this.fromHeight = DoomSectorReachPair.middleHeightOf(map.getSectors().get(this.from));
        this.toHeight = DoomSectorReachPair.middleHeightOf(map.getSectors().get(this.to));
    }

    /**
    Whether a pair is a cell of the matrix that a viewer may show: two different sectors of the map
    */
    public static isValid(map: DoomMap, from: number, to: number): boolean {
        const count = map.getSectors().size();
        return from >= 0 && to >= 0 && from < count && to < count && from !== to;
    }

    public getFrom(): number {
        return this.from;
    }

    public getTo(): number {
        return this.to;
    }

    /**
    Whether the REJECT lump has the bit of the pair (a shorter lump than the sectors need does not)
    */
    public isCovered(): boolean {
        return this.covered;
    }

    /**
    Whether the bit of the pair is set: the engine does not check the line of sight from one sector to the other
    */
    public isRejected(): boolean {
        return this.rejected;
    }

    public getFromCenter(): Vector2Dd {
        return this.fromCenter;
    }

    public getToCenter(): Vector2Dd {
        return this.toCenter;
    }

    /**
    The segment from the center of the first sector to the center of the second one, each end at the middle height of
    its sector and with the index of its sector
    */
    public getSightLine(): DoomMapLineFrame {
        return new DoomMapLineFrame(
            -1,
            DoomSectorReachPair.columnOf(this.from, this.fromCenter, this.fromHeight),
            DoomSectorReachPair.columnOf(this.to, this.toCenter, this.toHeight),
        );
    }

    /**
    The centroid of the area of the sub sectors of a sector, or the mean of the ends of its lines when they have no
    area, or the origin when it has neither
    @param sector the index of the sector among the sectors of the map
    */
    public static calculateSectorCenter(map: DoomMap, polygons: DoomBspLeafPolygons, sector: number): Vector2Dd {
        let area = 0.0;
        let x = 0.0;
        let y = 0.0;
        for (let leaf = 0; leaf < map.getLeaves().size() && leaf < polygons.getPolygonCount(); leaf++) {
            if (map.getLeafSector(leaf) !== sector) {
                continue;
            }
            const polygon = polygons.getPolygon(leaf);
            for (let i = 0; i < polygon.size(); i++) {
                const a = polygon.get(i);
                const b = polygon.get((i + 1) % polygon.size());
                const cross = a.x() * b.y() - b.x() * a.y();
                area += cross;
                x += (a.x() + b.x()) * cross;
                y += (a.y() + b.y()) * cross;
            }
        }
        if (Math.abs(area) > 1.0e-9) {
            return new Vector2Dd(x / (3.0 * area), y / (3.0 * area));
        }
        return DoomSectorReachPair.calculateLineCenter(map, sector);
    }

    private static calculateLineCenter(map: DoomMap, sector: number): Vector2Dd {
        let x = 0.0;
        let y = 0.0;
        let count = 0;
        for (let i = 0; i < map.getLines().size(); i++) {
            if (map.getLineSector(i, 0) !== sector && map.getLineSector(i, 1) !== sector) {
                continue;
            }
            const line = map.getLines().get(i);
            const start = map.getVertices().get(line.getStartVertex());
            const end = map.getVertices().get(line.getEndVertex());
            x += start.x() + end.x();
            y += start.y() + end.y();
            count += 2;
        }
        return count === 0 ? new Vector2Dd(0.0, 0.0) : new Vector2Dd(x / count, y / count);
    }

    private static middleHeightOf(sector: DoomSector): number {
        return Math.trunc((sector.getFloorHeight() + sector.getCeilingHeight()) / 2);
    }

    private static columnOf(sector: number, center: Vector2Dd, height: number): DoomMapVertexColumn {
        const heights = new ArrayList<number>();
        heights.add(height);
        return new DoomMapVertexColumn(sector, new Vector2Di(Math.round(center.x()), Math.round(center.y())), heights);
    }
}
