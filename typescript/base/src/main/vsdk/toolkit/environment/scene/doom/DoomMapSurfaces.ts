import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { FixedPointDefs } from "../../../mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.js";
import type { DoomMapMedia } from "../../../media/doom/DoomMapMedia.js";
import { DoomBspLeafPolygons } from "../../geometry/doom/DoomBspLeafPolygons.js";
import { DoomLineFlag } from "../../geometry/doom/DoomLineFlag.js";
import { DoomLineSpecial } from "../../geometry/doom/DoomLineSpecial.js";
import { DoomMap } from "../../geometry/doom/DoomMap.js";
import { DoomMapDynamicState } from "../../geometry/doom/DoomMapDynamicState.js";
import { DoomSurface } from "./DoomSurface.js";
import { _DoomMapSurfacesColumnRuns } from "./_DoomMapSurfacesColumnRuns.js";
import { _DoomMapSurfacesSegFrame } from "./_DoomMapSurfacesSegFrame.js";

/**
The surfaces of a map of the Doom engine, with their images placed as the
engine places them (R_StoreWallRange, R_RenderMaskedSegRange, R_MapPlane):
- the floor and the ceiling of each sub sector, with the flat of its sector
  aligned to the grid of 64 map units (the texel of (x, y) is (x, -y)), but
  the floors and the ceilings of the sky;
- the middle part of a seg of one side, from the floor to the ceiling; its
  texture hangs from the ceiling, or stands on the floor with
  DoomLineFlag.LOWER_TEXTURE_UNPEGGED;
- the lower part of a seg of two sides, up to the floor behind; its texture
  starts at the floor behind, or at the ceiling in front with
  LOWER_TEXTURE_UNPEGGED;
- the upper part of a seg of two sides, down to the ceiling behind, but
  between two ceilings of the sky; its texture stands on the ceiling behind,
  or hangs from the ceiling in front with DoomLineFlag.UPPER_TEXTURE_UNPEGGED;
- the middle part of a seg of two sides with a middle texture: the texture
  once, not repeated up nor down, hanging from the lower ceiling or, with
  LOWER_TEXTURE_UNPEGGED, standing on the higher floor, cut to the opening; only
  its opaque texels make surfaces, as quads of the columns with the same
  runs of opaque texels.
Every texture starts at the offset of the side plus the offset of the seg,
and goes down from the row offset of the side. The light level of a wall is
the one of its sector, a bit brighter along the y axis and a bit darker
along the x axis. The walls of the front side of a line with the special
DoomLineSpecial.SCROLL_FRONT_SIDE scroll.

C++ has two constructors: the one of the whole map, as it is (map and media),
and the one of some sub sectors and some segs of a map, with the heights, the
floor flats and the textures of a state of the map, and the polygons of its
sub sectors. TypeScript has one constructor whose last four parameters are
optional together, and a null map gives no surfaces, for `ofLineSide` (the
private constructor of Java). The nested classes `ColumnRuns` and `SegFrame` are
`_DoomMapSurfacesColumnRuns` and `_DoomMapSurfacesSegFrame`.
*/
export class DoomMapSurfaces {
    public static readonly LIGHT_LEVELS = 256;
    public static readonly WALL_CONTRAST = 16;

    private readonly surfaces: ArrayList<DoomSurface>;

    public constructor(
        map: DoomMap | null,
        media: DoomMapMedia,
        state: DoomMapDynamicState | null = null,
        polygons: DoomBspLeafPolygons | null = null,
        subSectors: ArrayList<number> | null = null,
        segs: ArrayList<number> | null = null,
    ) {
        this.surfaces = new ArrayList<DoomSurface>();
        if (map === null) {
            return;
        }
        if (state === null || polygons === null || subSectors === null || segs === null) {
            // The surfaces of the whole map, as it is
            const wholeState = new DoomMapDynamicState(map);
            const wholePolygons = new DoomBspLeafPolygons(map);
            this.build(
                map,
                media,
                wholeState,
                wholePolygons,
                DoomMapSurfaces.indexes(map.getLeaves().size()),
                DoomMapSurfaces.indexes(map.getLineSegments().size()),
            );
            return;
        }
        this.build(map, media, state, polygons, subSectors, segs);
    }

    /**
    The surfaces of the whole wall of one side of a line of a map, as it is, without the cuts of its segs
    @param line the index of the line in DoomMap.getLines()
    @param side the front side (0) or the back side (1), which the line has
    */
    public static ofLineSide(map: DoomMap, media: DoomMapMedia, line: number, side: number): DoomMapSurfaces {
        const wall = new DoomMapSurfaces(null, media);
        const l = map.getLines().get(line);
        const start = map.getVertices().get(side === 0 ? l.getStartVertex() : l.getEndVertex());
        const end = map.getVertices().get(side === 0 ? l.getEndVertex() : l.getStartVertex());
        wall.addWall(
            map,
            media,
            new DoomMapDynamicState(map),
            line,
            side,
            start,
            end,
            0,
            new ArrayList<_DoomMapSurfacesColumnRuns>(),
        );
        return wall;
    }

    /**
    The surfaces of the wall of one seg of a map, as it is
    @param segIndex the index of the seg in DoomMap.getLineSegments()
    */
    public static ofLineSegment(map: DoomMap, media: DoomMapMedia, segIndex: number): DoomMapSurfaces {
        const wall = new DoomMapSurfaces(null, media);
        wall.addSeg(map, media, new DoomMapDynamicState(map), segIndex, new ArrayList<_DoomMapSurfacesColumnRuns>());
        return wall;
    }

    /**
    The surfaces of a sector of a map, as it is: the floor and the ceiling of
    each of its sub sectors and the walls of the segs that face it (whose
    front sector it is), which are the walls of the sides of the lines that
    the sector has
    @param sector the index of the sector in DoomMap.getSectors()
    */
    public static ofSector(map: DoomMap, media: DoomMapMedia, sector: number): DoomMapSurfaces {
        return DoomMapSurfaces.ofSectorSet(map, media, DoomMapSurfaces.listOf(sector), true);
    }

    /**
    The surfaces of a map, as it is, but those that ofSector gives for a sector
    @param sector the index of the sector in DoomMap.getSectors()
    */
    public static withoutSector(map: DoomMap, media: DoomMapMedia, sector: number): DoomMapSurfaces {
        return DoomMapSurfaces.ofSectorSet(map, media, DoomMapSurfaces.listOf(sector), false);
    }

    /**
    The surfaces of some sectors of a map, as it is: what ofSector gives for
    each one, such as the two sectors of a cell of the REJECT matrix
    (DoomSectorReachPair)
    @param sectors indexes in DoomMap.getSectors()
    */
    public static ofSectors(map: DoomMap, media: DoomMapMedia, sectors: ArrayList<number>): DoomMapSurfaces {
        return DoomMapSurfaces.ofSectorSet(map, media, sectors, true);
    }

    /**
    The surfaces of a map, as it is, but those that ofSectors gives for some sectors
    @param sectors indexes in DoomMap.getSectors()
    */
    public static withoutSectors(map: DoomMap, media: DoomMapMedia, sectors: ArrayList<number>): DoomMapSurfaces {
        return DoomMapSurfaces.ofSectorSet(map, media, sectors, false);
    }

    /**
    The surfaces of some sub sectors of a map, as it is: the floor and the
    ceiling of each one and the walls of its segs, such as the leaves of a
    subtree of its BSP (DoomBspTree.getSubtreeLeaves)
    @param leaves indexes in DoomMap.getLeaves()
    */
    public static ofLeaves(map: DoomMap, media: DoomMapMedia, leaves: ArrayList<number>): DoomMapSurfaces {
        return DoomMapSurfaces.ofLeafSet(map, media, leaves, true);
    }

    /**
    The surfaces of a map, as it is, but those that ofLeaves gives for some sub sectors
    @param leaves indexes in DoomMap.getLeaves()
    */
    public static withoutLeaves(map: DoomMap, media: DoomMapMedia, leaves: ArrayList<number>): DoomMapSurfaces {
        return DoomMapSurfaces.ofLeafSet(map, media, leaves, false);
    }

    private static ofLeafSet(
        map: DoomMap,
        media: DoomMapMedia,
        leaves: ArrayList<number>,
        inside: boolean,
    ): DoomMapSurfaces {
        const marked = new Array<boolean>(map.getLeaves().size()).fill(false);
        for (const leaf of leaves) {
            if (leaf >= 0 && leaf < marked.length) {
                marked[leaf] = true;
            }
        }
        const subSectors = new ArrayList<number>();
        const segs = new ArrayList<number>();
        for (let i = 0; i < marked.length; i++) {
            if (marked[i] !== inside) {
                continue;
            }
            subSectors.add(i);
            const leaf = map.getLeaves().get(i);
            for (let k = 0; k < leaf.getLineSegmentCount(); k++) {
                segs.add(leaf.getFirstLineSegment() + k);
            }
        }
        return new DoomMapSurfaces(
            map,
            media,
            new DoomMapDynamicState(map),
            new DoomBspLeafPolygons(map),
            subSectors,
            segs,
        );
    }

    /**
    The surfaces of the sub sectors and the segs of some sectors, or of all the other ones
    */
    private static ofSectorSet(
        map: DoomMap,
        media: DoomMapMedia,
        sectors: ArrayList<number>,
        inside: boolean,
    ): DoomMapSurfaces {
        const marked = new Array<boolean>(map.getSectors().size()).fill(false);
        for (const sector of sectors) {
            if (sector >= 0 && sector < marked.length) {
                marked[sector] = true;
            }
        }
        const subSectors = new ArrayList<number>();
        for (let i = 0; i < map.getLeaves().size(); i++) {
            if (DoomMapSurfaces.isMarked(marked, map.getLeafSector(i)) === inside) {
                subSectors.add(i);
            }
        }
        const segs = new ArrayList<number>();
        for (let i = 0; i < map.getLineSegments().size(); i++) {
            if (DoomMapSurfaces.isMarked(marked, map.getLineSegmentFrontSector(i)) === inside) {
                segs.add(i);
            }
        }
        return new DoomMapSurfaces(
            map,
            media,
            new DoomMapDynamicState(map),
            new DoomBspLeafPolygons(map),
            subSectors,
            segs,
        );
    }

    private static isMarked(marked: readonly boolean[], sector: number): boolean {
        return sector >= 0 && sector < marked.length && marked[sector]!;
    }

    private static listOf(sector: number): ArrayList<number> {
        const sectors = new ArrayList<number>();
        sectors.add(sector);
        return sectors;
    }

    public getSurfaceCount(): number {
        return this.surfaces.size();
    }

    public getSurface(index: number): DoomSurface {
        return this.surfaces.get(index);
    }

    private static isSky(map: DoomMap, flat: string): boolean {
        return flat.toUpperCase() === map.getSkyBackground().getFlat().toUpperCase();
    }

    private static hasTexture(name: string): boolean {
        return name.length !== 0 && name !== "-";
    }

    private static minimum(a: number, b: number): number {
        return a < b ? a : b;
    }

    private static maximum(a: number, b: number): number {
        return a > b ? a : b;
    }

    /**
    A height of the state in map units
    */
    private static unitsOf(height: number): number {
        return height / FixedPointDefs.FRACUNIT;
    }

    private static indexes(count: number): ArrayList<number> {
        const all = new ArrayList<number>();
        for (let i = 0; i < count; i++) {
            all.add(i);
        }
        return all;
    }

    private build(
        map: DoomMap,
        media: DoomMapMedia,
        state: DoomMapDynamicState,
        polygons: DoomBspLeafPolygons,
        subSectors: ArrayList<number>,
        segs: ArrayList<number>,
    ): void {
        for (let i = 0; i < subSectors.size(); i++) {
            this.addFlats(map, state, polygons, subSectors.get(i));
        }
        const runs = new ArrayList<_DoomMapSurfacesColumnRuns>();
        for (let i = 0; i < segs.size(); i++) {
            this.addSeg(map, media, state, segs.get(i), runs);
        }
    }

    private addFlats(map: DoomMap, state: DoomMapDynamicState, polygons: DoomBspLeafPolygons, subSector: number): void {
        const polygon = polygons.getPolygon(subSector);
        const sectorIndex = map.getLeafSector(subSector);
        if (polygon.size() < 3 || sectorIndex === DoomMap.NO_SECTOR) {
            return;
        }
        const sector = map.getSectors().get(sectorIndex);
        const light = sector.getLightLevel() & (DoomMapSurfaces.LIGHT_LEVELS - 1);
        const floorHeight = DoomMapSurfaces.unitsOf(state.getFloorZ(sectorIndex));
        const ceilingHeight = DoomMapSurfaces.unitsOf(state.getCeilingZ(sectorIndex));
        const floorFlat = state.getFloorFlat(sectorIndex);
        const floor = new ArrayList<Vector3Dd>();
        const floorTexels = new ArrayList<Vector2Dd>();
        const ceiling = new ArrayList<Vector3Dd>();
        const ceilingTexels = new ArrayList<Vector2Dd>();
        for (let j = 0; j < polygon.size(); j++) {
            const point = polygon.get(j);
            floor.add(new Vector3Dd(point.x(), point.y(), floorHeight));
            floorTexels.add(new Vector2Dd(point.x(), -point.y()));
            // Clockwise seen from above, so that it faces down
            const reversed = polygon.get(polygon.size() - 1 - j);
            ceiling.add(new Vector3Dd(reversed.x(), reversed.y(), ceilingHeight));
            ceilingTexels.add(new Vector2Dd(reversed.x(), -reversed.y()));
        }
        if (!DoomMapSurfaces.isSky(map, floorFlat)) {
            this.surfaces.add(new DoomSurface(DoomSurface.FLOOR, floorFlat, light, floor, floorTexels));
        }
        if (!DoomMapSurfaces.isSky(map, sector.getCeilingFlat())) {
            this.surfaces.add(
                new DoomSurface(DoomSurface.CEILING, sector.getCeilingFlat(), light, ceiling, ceilingTexels),
            );
        }
    }

    private addSeg(
        map: DoomMap,
        media: DoomMapMedia,
        state: DoomMapDynamicState,
        segIndex: number,
        runs: ArrayList<_DoomMapSurfacesColumnRuns>,
    ): void {
        const seg = map.getLineSegments().get(segIndex);
        this.addWall(
            map,
            media,
            state,
            seg.getLine(),
            seg.getSide(),
            map.getVertices().get(seg.getStartVertex()),
            map.getVertices().get(seg.getEndVertex()),
            seg.getOffset(),
            runs,
        );
    }

    /**
    The parts of the wall of a side of a line from start to end, which is offset map units after the start of the side
    */
    private addWall(
        map: DoomMap,
        media: DoomMapMedia,
        state: DoomMapDynamicState,
        lineIndex: number,
        sideOfLine: number,
        start: Vector2Di,
        end: Vector2Di,
        offset: number,
        runs: ArrayList<_DoomMapSurfacesColumnRuns>,
    ): void {
        const frontIndex = map.getLineSector(lineIndex, sideOfLine);
        if (frontIndex === DoomMap.NO_SECTOR) {
            return;
        }
        const line = map.getLines().get(lineIndex);
        const sideIndex = line.getSide(sideOfLine);
        const side = map.getLineSides().get(sideIndex);
        const upperTexture = state.getTexture(sideIndex, DoomMapDynamicState.UPPER);
        const middleTexture = state.getTexture(sideIndex, DoomMapDynamicState.MIDDLE);
        const lowerTexture = state.getTexture(sideIndex, DoomMapDynamicState.LOWER);
        const front = map.getSectors().get(frontIndex);
        let light = front.getLightLevel() & (DoomMapSurfaces.LIGHT_LEVELS - 1);
        if (start.x() === end.x()) {
            light += DoomMapSurfaces.WALL_CONTRAST;
        } else if (start.y() === end.y()) {
            light -= DoomMapSurfaces.WALL_CONTRAST;
        }
        light = light < 0 ? 0 : light >= DoomMapSurfaces.LIGHT_LEVELS ? DoomMapSurfaces.LIGHT_LEVELS - 1 : light;
        const frame = new _DoomMapSurfacesSegFrame(
            new Vector2Dd(start.x(), start.y()),
            new Vector2Dd(end.x(), end.y()),
            (side.getTextureOffset().x() + offset) | 0,
            light,
            sideOfLine === 0 && DoomLineSpecial.SCROLL_FRONT_SIDE.isSpecial(state.getLineSpecial(lineIndex)),
        );
        const rowOffset = side.getTextureOffset().y();
        const frontFloor = DoomMapSurfaces.unitsOf(state.getFloorZ(frontIndex));
        const frontTop = DoomMapSurfaces.unitsOf(state.getCeilingZ(frontIndex));
        let frontCeiling = frontTop;
        const backIndex = map.getLineSector(lineIndex, sideOfLine ^ 1);
        if (backIndex === DoomMap.NO_SECTOR) {
            const height = media.getTexture(middleTexture).getHeight();
            const middle = line.hasFlag(DoomLineFlag.LOWER_TEXTURE_UNPEGGED) ? frontFloor + height : frontCeiling;
            this.addPart(
                frame,
                middleTexture,
                frontFloor,
                frontCeiling,
                middle + rowOffset,
                DoomMapDynamicState.MIDDLE,
            );
            return;
        }
        const back = map.getSectors().get(backIndex);
        const backFloor = DoomMapSurfaces.unitsOf(state.getFloorZ(backIndex));
        const backCeiling = DoomMapSurfaces.unitsOf(state.getCeilingZ(backIndex));
        // Between two skies, the wall above the lower ceiling is not drawn
        if (DoomMapSurfaces.isSky(map, front.getCeilingFlat()) && DoomMapSurfaces.isSky(map, back.getCeilingFlat())) {
            frontCeiling = backCeiling;
        }
        if (backCeiling < frontCeiling) {
            const height = media.getTexture(upperTexture).getHeight();
            const middle = line.hasFlag(DoomLineFlag.UPPER_TEXTURE_UNPEGGED) ? frontCeiling : backCeiling + height;
            this.addPart(frame, upperTexture, backCeiling, frontCeiling, middle + rowOffset, DoomMapDynamicState.UPPER);
        }
        if (backFloor > frontFloor) {
            const middle = line.hasFlag(DoomLineFlag.LOWER_TEXTURE_UNPEGGED) ? frontCeiling : backFloor;
            this.addPart(frame, lowerTexture, frontFloor, backFloor, middle + rowOffset, DoomMapDynamicState.LOWER);
        }
        if (DoomMapSurfaces.hasTexture(middleTexture)) {
            const columns = DoomMapSurfaces.runsOf(runs, media, middleTexture);
            const height = media.getTexture(middleTexture).getHeight();
            const low = DoomMapSurfaces.maximum(frontFloor, backFloor);
            const high = DoomMapSurfaces.minimum(frontTop, backCeiling);
            const middle = line.hasFlag(DoomLineFlag.LOWER_TEXTURE_UNPEGGED) ? low + height : high;
            this.addMaskedPart(frame, columns, low, high, middle + rowOffset, height);
        }
    }

    /**
    A part of a wall that repeats its texture, empty when it is missing
    */
    private addPart(
        frame: _DoomMapSurfacesSegFrame,
        texture: string,
        bottom: number,
        top: number,
        middle: number,
        sidePart: number,
    ): void {
        if (top <= bottom) {
            return;
        }
        const image = DoomMapSurfaces.hasTexture(texture) ? texture : "";
        this.surfaces.add(
            frame.quad(
                image,
                frame.getFirstColumn(),
                frame.getFirstColumn() + frame.getLength(),
                bottom,
                top,
                middle,
                sidePart,
            ),
        );
    }

    /**
    The opaque texels of a texture shown once between the heights middle - height and middle, cut to bottom and top
    */
    private addMaskedPart(
        frame: _DoomMapSurfacesSegFrame,
        runs: _DoomMapSurfacesColumnRuns,
        bottom: number,
        top: number,
        middle: number,
        height: number,
    ): void {
        const width = runs.getWidth();
        const first = frame.getFirstColumn();
        const last = first + frame.getLength();
        if (width === 0 || top <= bottom || height <= 0 || last <= first) {
            return;
        }
        let from = first;
        while (from < last) {
            // The columns from "from" up to "to" with the same runs as the column of "from"
            const column = ((Math.floor(from) % width) + width) % width;
            let to = DoomMapSurfaces.minimum(Math.floor(from) + 1.0, last);
            while (to < last && runs.sameRuns(column, ((Math.floor(to) % width) + width) % width)) {
                to = DoomMapSurfaces.minimum(to + 1.0, last);
            }
            const columnRuns = runs.getRuns(column);
            for (let r = 0; r + 1 < columnRuns.size(); r += 2) {
                const runTop = DoomMapSurfaces.minimum(middle - columnRuns.get(r), top);
                const runBottom = DoomMapSurfaces.maximum(middle - columnRuns.get(r + 1), bottom);
                if (runBottom < runTop) {
                    this.surfaces.add(
                        frame.quad(runs.getName(), from, to, runBottom, runTop, middle, DoomMapDynamicState.MIDDLE),
                    );
                }
            }
            from = to;
        }
    }

    private static runsOf(
        runs: ArrayList<_DoomMapSurfacesColumnRuns>,
        media: DoomMapMedia,
        texture: string,
    ): _DoomMapSurfacesColumnRuns {
        for (let i = 0; i < runs.size(); i++) {
            if (runs.get(i).getName().toUpperCase() === texture.toUpperCase()) {
                return runs.get(i);
            }
        }
        runs.add(new _DoomMapSurfacesColumnRuns(texture, media.getTexture(texture)));
        return runs.get(runs.size() - 1);
    }
}
