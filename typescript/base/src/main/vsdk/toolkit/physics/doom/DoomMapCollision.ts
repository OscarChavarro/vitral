import { ArrayList } from "../../../../java/util/ArrayList.js";
import { Bounds2Di } from "../../mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "../../mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspNode } from "../../environment/geometry/doom/DoomBspNode.js";
import { DoomDirectedLine } from "../../environment/geometry/doom/DoomDirectedLine.js";
import { DoomLineFlag } from "../../environment/geometry/doom/DoomLineFlag.js";
import { DoomLineSideIndex } from "../../environment/geometry/doom/DoomLineSideIndex.js";
import { DoomLineBlockGrid } from "../../environment/geometry/doom/DoomLineBlockGrid.js";
import type { DoomMap } from "../../environment/geometry/doom/DoomMap.js";
import type { DoomMapDynamicState } from "../../environment/geometry/doom/DoomMapDynamicState.js";
import { DoomPlanarGeometry } from "../../environment/geometry/doom/DoomPlanarGeometry.js";
import { FixedPoint } from "../../mathCore/numericalAnalysis/fixedPointArithmetic/FixedPoint.js";
import { FixedPointDefs } from "../../mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.js";
import { LookUpTableTrigonometric } from "../../mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.js";
import { LookUpTableTrigonometricDefs } from "../../mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.js";
import type { DoomBody } from "./DoomBody.js";
import { DoomPlacement } from "./DoomPlacement.js";
import { DoomWall } from "./DoomWall.js";
import type { DoomWallCrossings } from "./DoomWallCrossings.js";

/**
The walls of a map that stop a body, as the Doom engine clips the moves of
the player (P_CheckPosition, P_TryMove and P_SlideMove, over the block
map): the one sided lines, the lines that block, the steps up of more than
24 units and the openings lower than the body.  The things of the map are
not obstacles.  Through the two sided walls (throughTwoSidedWalls), only the
one sided lines stop the body: a line with a sector behind it does not stop
it whatever its opening (a closed door, a step, a window), and the body
walks on the floor of the sector where it is.  It keeps its own copy of the
walls of the map, which do not change, and reads the heights of the floors
and the ceilings from a state of the map, which must outlive it: a move
changes the body that it receives

The fixed point arithmetic is the C++ `int` one: sums and differences wrap
to 32 bits (`| 0`) and the binary angles are unsigned (`>>> 0`). The C++
reference parameters (`fixed_t &`, `int &`) are arrays of one number.
*/
export class DoomMapCollision {
    // The size of a block of the block map, in fixed point: 128 units
    private static readonly MAP_BLOCK_SHIFT = FixedPointDefs.FRACBITS + 7;
    private static readonly MAP_BLOCK_SIZE = 1 << DoomMapCollision.MAP_BLOCK_SHIFT;
    // From fixed point to the fraction of a block in fixed point
    private static readonly MAP_BLOCK_TO_FRACTION = DoomMapCollision.MAP_BLOCK_SHIFT - FixedPointDefs.FRACBITS;
    // The most blocks that a trace crosses
    private static readonly MAXIMUM_TRACE_BLOCKS = 64;
    // What a slide keeps away from the wall that stops it
    private static readonly SLIDE_MARGIN = 0x800;
    private static readonly INT_MAX = 2147483647;

    // The highest step up that a body climbs
    public static readonly MAXIMUM_STEP = 24 * FixedPointDefs.FRACUNIT;

    private readonly state: DoomMapDynamicState;
    private readonly throughTwoSidedWalls: boolean;
    private readonly walls: ArrayList<DoomWall>;
    private readonly subSectorSectors: ArrayList<number>;
    private readonly nodes: ArrayList<DoomBspNode>;
    private readonly blockMap: DoomLineBlockGrid;

    /**
    The walls of a map: with inThroughTwoSidedWalls, only its one sided lines
    stop a body
    */
    public constructor(map: DoomMap, inState: DoomMapDynamicState, inThroughTwoSidedWalls = false) {
        this.state = inState;
        this.throughTwoSidedWalls = inThroughTwoSidedWalls;
        this.walls = new ArrayList<DoomWall>();
        this.subSectorSectors = new ArrayList<number>();
        this.nodes = new ArrayList<DoomBspNode>(map.getNodes());
        this.blockMap = new DoomLineBlockGrid(map.getLineBlockGrid().getWords());
        const vertices = map.getVertices();
        for (let i = 0; i < map.getLines().size(); i++) {
            const lineDef = map.getLines().get(i);
            const start = vertices.get(lineDef.getStartVertex());
            const end = vertices.get(lineDef.getEndVertex());
            const x1 = start.x() << FixedPointDefs.FRACBITS;
            const y1 = start.y() << FixedPointDefs.FRACBITS;
            const x2 = end.x() << FixedPointDefs.FRACBITS;
            const y2 = end.y() << FixedPointDefs.FRACBITS;
            const box = new Bounds2Di(
                new Vector2Di(x1 < x2 ? x1 : x2, y1 < y2 ? y1 : y2),
                new Vector2Di(x1 < x2 ? x2 : x1, y1 < y2 ? y2 : y1),
            );
            this.walls.add(
                new DoomWall(
                    new DoomDirectedLine(x1, y1, (x2 - x1) | 0, (y2 - y1) | 0),
                    box,
                    DoomPlanarGeometry.slopeOf((x2 - x1) | 0, (y2 - y1) | 0),
                    lineDef.getFlags(),
                    DoomMapCollision.sectorOfSide(map, lineDef.getFrontSide()),
                    DoomMapCollision.sectorOfSide(map, lineDef.getBackSide()),
                ),
            );
        }
        for (let i = 0; i < map.getLeaves().size(); i++) {
            this.subSectorSectors.add(map.getLeafSector(i));
        }
    }

    /**
    The sector of a side of a line, or NO_SECTOR when it has no such side
    */
    private static sectorOfSide(map: DoomMap, side: number): number {
        if (side === DoomLineSideIndex.NO_SIDE.getIndex() || side < 0 || side >= map.getLineSides().size()) {
            return DoomWall.NO_SECTOR;
        }
        return map.getLineSides().get(side).getSector();
    }

    /**
    Whether a wall crosses a box (the tests of PIT_CheckLine before the ones of
    the openings)
    */
    private static touches(wall: DoomWall, box: Bounds2Di): boolean {
        const wallBox = wall.getBox();
        if (
            box.getMaximum().x() <= wallBox.getMinimum().x() ||
            box.getMinimum().x() >= wallBox.getMaximum().x() ||
            box.getMaximum().y() <= wallBox.getMinimum().y() ||
            box.getMinimum().y() >= wallBox.getMaximum().y()
        ) {
            return false;
        }
        const line = wall.getLine();
        return (
            DoomPlanarGeometry.boxOnLineSide(
                box,
                line.getX(),
                line.getY(),
                line.getDirectionX(),
                line.getDirectionY(),
                wall.getSlope(),
            ) === -1
        );
    }

    public getFloorZ(sector: number): number {
        return this.state.getFloorZ(sector);
    }

    public getCeilingZ(sector: number): number {
        return this.state.getCeilingZ(sector);
    }

    public getWallCount(): number {
        return this.walls.size();
    }

    public getWall(i: number): DoomWall {
        return this.walls.get(i);
    }

    /**
    The origin of the block map, in fixed point
    */
    private blockOriginX(): number {
        return this.blockMap.getOrigin().x() << FixedPointDefs.FRACBITS;
    }

    private blockOriginY(): number {
        return this.blockMap.getOrigin().y() << FixedPointDefs.FRACBITS;
    }

    private hasBlock(column: number, row: number): boolean {
        return (
            this.blockMap.hasHeader() &&
            column >= 0 &&
            row >= 0 &&
            column < this.blockMap.getColumns() &&
            row < this.blockMap.getRows()
        );
    }

    /**
    The sector of the sub sector where a point is (R_PointInSubsector)
    */
    public sectorAt(x: number, y: number): number {
        let child = 0;
        if (this.nodes.size() === 0) {
            child = DoomBspNode.LEAF_FLAG;
        } else {
            child = this.nodes.size() - 1;
        }
        while (!DoomBspNode.isLeaf(child)) {
            const node = this.nodes.get(child);
            const side = DoomPlanarGeometry.pointOnSide(
                x,
                y,
                node.getPartitionOrigin().x() << FixedPointDefs.FRACBITS,
                node.getPartitionOrigin().y() << FixedPointDefs.FRACBITS,
                node.getPartitionDirection().x() << FixedPointDefs.FRACBITS,
                node.getPartitionDirection().y() << FixedPointDefs.FRACBITS,
            );
            child = node.getChild(side);
        }
        const subSector = DoomBspNode.indexOf(child);
        if (subSector >= this.subSectorSectors.size()) {
            return DoomWall.NO_SECTOR;
        }
        return this.subSectorSectors.get(subSector);
    }

    /**
    P_LineOpening: the top, the bottom and the lowest floor of the opening
    of a two sided wall
    */
    private opening(wall: DoomWall, top: number[], bottom: number[], lowFloor: number[]): void {
        const front = wall.getFrontSector();
        const back = wall.getBackSector();
        top[0] =
            this.state.getCeilingZ(front) < this.state.getCeilingZ(back)
                ? this.state.getCeilingZ(front)
                : this.state.getCeilingZ(back);
        if (this.state.getFloorZ(front) > this.state.getFloorZ(back)) {
            bottom[0] = this.state.getFloorZ(front);
            lowFloor[0] = this.state.getFloorZ(back);
        } else {
            bottom[0] = this.state.getFloorZ(back);
            lowFloor[0] = this.state.getFloorZ(front);
        }
    }

    /**
    PIT_CheckLine for the player: false when the wall stops the box
    */
    private checkWall(
        wall: DoomWall,
        box: Bounds2Di,
        floorZ: number[],
        ceilingZ: number[],
        dropOffZ: number[],
    ): boolean {
        const wallBox = wall.getBox();
        if (
            box.getMaximum().x() <= wallBox.getMinimum().x() ||
            box.getMinimum().x() >= wallBox.getMaximum().x() ||
            box.getMaximum().y() <= wallBox.getMinimum().y() ||
            box.getMinimum().y() >= wallBox.getMaximum().y()
        ) {
            return true;
        }
        const line = wall.getLine();
        if (
            DoomPlanarGeometry.boxOnLineSide(
                box,
                line.getX(),
                line.getY(),
                line.getDirectionX(),
                line.getDirectionY(),
                wall.getSlope(),
            ) !== -1
        ) {
            return true;
        }
        // A one sided line, or a line that blocks everything
        if (wall.getBackSector() === DoomWall.NO_SECTOR || wall.getFrontSector() === DoomWall.NO_SECTOR) {
            return false;
        }
        if (this.throughTwoSidedWalls) {
            return true; // a wall with a sector behind it neither stops nor clips, even when it blocks
        }
        if (DoomLineFlag.BLOCKS.isIn(wall.getFlags())) {
            return false;
        }
        const top = [0];
        const bottom = [0];
        const lowFloor = [0];
        this.opening(wall, top, bottom, lowFloor);
        if (top[0]! < ceilingZ[0]!) {
            ceilingZ[0] = top[0]!;
        }
        if (bottom[0]! > floorZ[0]!) {
            floorZ[0] = bottom[0]!;
        }
        if (lowFloor[0]! < dropOffZ[0]!) {
            dropOffZ[0] = lowFloor[0]!;
        }
        return true;
    }

    /**
    What a body of the given radius finds at a position
    */
    public checkPosition(x: number, y: number, radius: number): DoomPlacement {
        return this.place(x, y, radius, null);
    }

    /**
    P_CheckPosition, adding to touched (when it is not null) the walls that
    the box touches and do not stop it
    */
    /// BORROW: `touchedRef`: valid during the call
    private place(x: number, y: number, radius: number, touchedRef: ArrayList<number> | null): DoomPlacement {
        const box = new Bounds2Di(
            new Vector2Di((x - radius) | 0, (y - radius) | 0),
            new Vector2Di((x + radius) | 0, (y + radius) | 0),
        );
        const sector = this.sectorAt(x, y);
        const floorZ = [sector === DoomWall.NO_SECTOR ? 0 : this.state.getFloorZ(sector)];
        const ceilingZ = [sector === DoomWall.NO_SECTOR ? 0 : this.state.getCeilingZ(sector)];
        const dropOffZ = [floorZ[0]!];
        if (!this.blockMap.hasHeader()) {
            for (let i = 0; i < this.walls.size(); i++) {
                if (!this.checkWall(this.walls.get(i), box, floorZ, ceilingZ, dropOffZ)) {
                    return new DoomPlacement(false, floorZ[0]!, ceilingZ[0]!, dropOffZ[0]!);
                }
                if (touchedRef !== null && DoomMapCollision.touches(this.walls.get(i), box)) {
                    touchedRef.add(i);
                }
            }
            return new DoomPlacement(true, floorZ[0]!, ceilingZ[0]!, dropOffZ[0]!);
        }
        const left = ((box.getMinimum().x() - this.blockOriginX()) | 0) >> DoomMapCollision.MAP_BLOCK_SHIFT;
        const right = ((box.getMaximum().x() - this.blockOriginX()) | 0) >> DoomMapCollision.MAP_BLOCK_SHIFT;
        const bottom = ((box.getMinimum().y() - this.blockOriginY()) | 0) >> DoomMapCollision.MAP_BLOCK_SHIFT;
        const top = ((box.getMaximum().y() - this.blockOriginY()) | 0) >> DoomMapCollision.MAP_BLOCK_SHIFT;
        const words = this.blockMap.getWords();
        for (let column = left; column <= right; column++) {
            for (let row = bottom; row <= top; row++) {
                if (!this.hasBlock(column, row)) {
                    continue;
                }
                // As the engine, the list starts with the line 0
                for (
                    let k = this.blockMap.getListOffset(column, row);
                    k < words.size() && words.get(k) !== DoomLineBlockGrid.LIST_END;
                    k++
                ) {
                    const wall = words.get(k) & 0xffff;
                    if (wall >= this.walls.size()) {
                        continue;
                    }
                    if (!this.checkWall(this.walls.get(wall), box, floorZ, ceilingZ, dropOffZ)) {
                        return new DoomPlacement(false, floorZ[0]!, ceilingZ[0]!, dropOffZ[0]!);
                    }
                    if (touchedRef !== null && DoomMapCollision.touches(this.walls.get(wall), box)) {
                        touchedRef.add(wall);
                    }
                }
            }
        }
        return new DoomPlacement(true, floorZ[0]!, ceilingZ[0]!, dropOffZ[0]!);
    }

    /**
    Moves the body to a position when it fits there; false when it stays.
    The crossings, when they are not null, hear of the walls crossed
    */
    /// BORROW: `crossingsRef`: valid during the call
    public tryMove(body: DoomBody, x: number, y: number, crossingsRef: DoomWallCrossings | null = null): boolean {
        const touched = new ArrayList<number>();
        const placement = this.place(x, y, body.getRadius(), crossingsRef === null ? null : touched);
        if (!placement.isFree()) {
            return false;
        }
        let ceilingZ = placement.getCeilingZ();
        if (this.throughTwoSidedWalls) {
            // Any step and any opening: the body stands on the floor of the sector, with room under its ceiling
            if (ceilingZ < ((placement.getFloorZ() + body.getHeight()) | 0)) {
                ceilingZ = (placement.getFloorZ() + body.getHeight()) | 0;
            }
        } else if (((placement.getCeilingZ() - placement.getFloorZ()) | 0) < body.getHeight()) {
            return false; // it does not fit
        } else if (((placement.getCeilingZ() - body.getZ()) | 0) < body.getHeight()) {
            return false; // it must lower itself to fit
        } else if (((placement.getFloorZ() - body.getZ()) | 0) > DoomMapCollision.MAXIMUM_STEP) {
            return false; // too big a step up
        }
        // The player may go down any drop
        const oldX = body.getX();
        const oldY = body.getY();
        body.moveTo(x, y, placement.getFloorZ(), ceilingZ);
        // The walls crossed, from the last one touched
        for (let i = touched.size() - 1; i >= 0; i--) {
            const line = this.walls.get(touched.get(i)).getLine();
            const side = DoomPlanarGeometry.pointOnLineSide(
                body.getX(),
                body.getY(),
                line.getX(),
                line.getY(),
                line.getDirectionX(),
                line.getDirectionY(),
            );
            const oldSide = DoomPlanarGeometry.pointOnLineSide(
                oldX,
                oldY,
                line.getX(),
                line.getY(),
                line.getDirectionX(),
                line.getDirectionY(),
            );
            if (side !== oldSide) {
                crossingsRef!.crossWall(touched.get(i), oldSide);
            }
        }
        return true;
    }

    /**
    P_ThingHeightClip, after a floor or a ceiling moved: the floor and the
    ceiling where the body is, with the body on its floor when it stood on
    it, or else under its ceiling; false when the body does not fit there
    */
    public clipHeight(body: DoomBody): boolean {
        const onFloor = body.getZ() === body.getFloorZ();
        const placement = this.checkPosition(body.getX(), body.getY(), body.getRadius());
        body.moveTo(body.getX(), body.getY(), placement.getFloorZ(), placement.getCeilingZ());
        if (onFloor) {
            body.setZ(body.getFloorZ());
        } else if (((body.getZ() + body.getHeight()) | 0) > body.getCeilingZ()) {
            body.setZ((body.getCeilingZ() - body.getHeight()) | 0);
        }
        return ((body.getCeilingZ() - body.getFloorZ()) | 0) >= body.getHeight();
    }

    /**
    The height of the opening of a wall (P_LineOpening), 0 for a one sided
    wall
    */
    public getOpeningHeight(wall: number): number {
        const line = this.walls.get(wall);
        if (line.getBackSector() === DoomWall.NO_SECTOR || line.getFrontSector() === DoomWall.NO_SECTOR) {
            return 0;
        }
        const top = [0];
        const bottom = [0];
        const lowFloor = [0];
        this.opening(line, top, bottom, lowFloor);
        return (top[0]! - bottom[0]!) | 0;
    }

    /**
    Whether the body stops at a wall crossed by its slide
    */
    private stopsSlide(body: DoomBody, wall: DoomWall): boolean {
        if (!DoomLineFlag.TWO_SIDED.isIn(wall.getFlags())) {
            const line = wall.getLine();
            // The body slides along the back of a one sided line
            return (
                DoomPlanarGeometry.pointOnLineSide(
                    body.getX(),
                    body.getY(),
                    line.getX(),
                    line.getY(),
                    line.getDirectionX(),
                    line.getDirectionY(),
                ) === 0
            );
        }
        if (wall.getBackSector() === DoomWall.NO_SECTOR || wall.getFrontSector() === DoomWall.NO_SECTOR) {
            return true; // no opening
        }
        if (this.throughTwoSidedWalls) {
            return false;
        }
        const top = [0];
        const bottom = [0];
        const lowFloor = [0];
        this.opening(wall, top, bottom, lowFloor);
        return (
            ((top[0]! - bottom[0]!) | 0) < body.getHeight() ||
            ((top[0]! - body.getZ()) | 0) < body.getHeight() ||
            ((bottom[0]! - body.getZ()) | 0) > DoomMapCollision.MAXIMUM_STEP
        );
    }

    /**
    P_PathTraverse: the walls that a trace crosses, with the fractions of
    the trace where it crosses them
    */
    private intercepts(
        x1: number,
        y1: number,
        x2: number,
        y2: number,
        fractions: ArrayList<number>,
        crossed: ArrayList<number>,
    ): void {
        const FRACUNIT = FixedPointDefs.FRACUNIT;
        const FRACBITS = FixedPointDefs.FRACBITS;
        // Do not start exactly on a line of the block map
        if ((((x1 - this.blockOriginX()) | 0) & (DoomMapCollision.MAP_BLOCK_SIZE - 1)) === 0) {
            x1 = (x1 + FRACUNIT) | 0;
        }
        if ((((y1 - this.blockOriginY()) | 0) & (DoomMapCollision.MAP_BLOCK_SIZE - 1)) === 0) {
            y1 = (y1 + FRACUNIT) | 0;
        }
        const trace = new DoomDirectedLine(x1, y1, (x2 - x1) | 0, (y2 - y1) | 0);
        const visited = new ArrayList<boolean>(this.walls.size());
        for (let i = 0; i < this.walls.size(); i++) {
            visited.add(false);
        }
        // The walls that the trace crosses, block by block (P_PathTraverse)
        x1 = (x1 - this.blockOriginX()) | 0;
        y1 = (y1 - this.blockOriginY()) | 0;
        x2 = (x2 - this.blockOriginX()) | 0;
        y2 = (y2 - this.blockOriginY()) | 0;
        const blockX1 = x1 >> DoomMapCollision.MAP_BLOCK_SHIFT;
        const blockY1 = y1 >> DoomMapCollision.MAP_BLOCK_SHIFT;
        const blockX2 = x2 >> DoomMapCollision.MAP_BLOCK_SHIFT;
        const blockY2 = y2 >> DoomMapCollision.MAP_BLOCK_SHIFT;
        let stepX: number;
        let stepY: number;
        let partial: number;
        let deltaX: number;
        let deltaY: number;
        if (blockX2 > blockX1) {
            stepX = 1;
            partial = FRACUNIT - ((x1 >> DoomMapCollision.MAP_BLOCK_TO_FRACTION) & (FRACUNIT - 1));
            deltaY = FixedPoint.fixedDiv((y2 - y1) | 0, Math.abs((x2 - x1) | 0) | 0);
        } else if (blockX2 < blockX1) {
            stepX = -1;
            partial = (x1 >> DoomMapCollision.MAP_BLOCK_TO_FRACTION) & (FRACUNIT - 1);
            deltaY = FixedPoint.fixedDiv((y2 - y1) | 0, Math.abs((x2 - x1) | 0) | 0);
        } else {
            stepX = 0;
            partial = FRACUNIT;
            deltaY = 256 * FRACUNIT;
        }
        let interceptY = ((y1 >> DoomMapCollision.MAP_BLOCK_TO_FRACTION) + FixedPoint.fixedMul(partial, deltaY)) | 0;
        if (blockY2 > blockY1) {
            stepY = 1;
            partial = FRACUNIT - ((y1 >> DoomMapCollision.MAP_BLOCK_TO_FRACTION) & (FRACUNIT - 1));
            deltaX = FixedPoint.fixedDiv((x2 - x1) | 0, Math.abs((y2 - y1) | 0) | 0);
        } else if (blockY2 < blockY1) {
            stepY = -1;
            partial = (y1 >> DoomMapCollision.MAP_BLOCK_TO_FRACTION) & (FRACUNIT - 1);
            deltaX = FixedPoint.fixedDiv((x2 - x1) | 0, Math.abs((y2 - y1) | 0) | 0);
        } else {
            stepY = 0;
            partial = FRACUNIT;
            deltaX = 256 * FRACUNIT;
        }
        let interceptX = ((x1 >> DoomMapCollision.MAP_BLOCK_TO_FRACTION) + FixedPoint.fixedMul(partial, deltaX)) | 0;
        let column = blockX1;
        let row = blockY1;
        const words = this.blockMap.getWords();
        for (let count = 0; count < DoomMapCollision.MAXIMUM_TRACE_BLOCKS; count++) {
            if (this.hasBlock(column, row)) {
                for (
                    let k = this.blockMap.getListOffset(column, row);
                    k < words.size() && words.get(k) !== DoomLineBlockGrid.LIST_END;
                    k++
                ) {
                    const index = words.get(k) & 0xffff;
                    if (index >= this.walls.size() || visited.get(index)) {
                        continue;
                    }
                    visited.set(index, true);
                    const line = this.walls.get(index).getLine();
                    let side1: number;
                    let side2: number;
                    const endX = (line.getX() + line.getDirectionX()) | 0;
                    const endY = (line.getY() + line.getDirectionY()) | 0;
                    const traceEndX = (trace.getX() + trace.getDirectionX()) | 0;
                    const traceEndY = (trace.getY() + trace.getDirectionY()) | 0;
                    if (
                        trace.getDirectionX() > FRACUNIT * 16 ||
                        trace.getDirectionY() > FRACUNIT * 16 ||
                        trace.getDirectionX() < -FRACUNIT * 16 ||
                        trace.getDirectionY() < -FRACUNIT * 16
                    ) {
                        side1 = DoomPlanarGeometry.pointOnDivlineSide(line.getX(), line.getY(), trace);
                        side2 = DoomPlanarGeometry.pointOnDivlineSide(endX, endY, trace);
                    } else {
                        side1 = DoomPlanarGeometry.pointOnLineSide(
                            trace.getX(),
                            trace.getY(),
                            line.getX(),
                            line.getY(),
                            line.getDirectionX(),
                            line.getDirectionY(),
                        );
                        side2 = DoomPlanarGeometry.pointOnLineSide(
                            traceEndX,
                            traceEndY,
                            line.getX(),
                            line.getY(),
                            line.getDirectionX(),
                            line.getDirectionY(),
                        );
                    }
                    if (side1 === side2) {
                        continue; // the line is not crossed
                    }
                    const fraction = DoomPlanarGeometry.interceptVector(trace, line);
                    if (fraction < 0) {
                        continue; // behind the start
                    }
                    fractions.add(fraction);
                    crossed.add(index);
                }
            }
            if (column === blockX2 && row === blockY2) {
                break;
            }
            if (interceptY >> FRACBITS === row) {
                interceptY = (interceptY + deltaY) | 0;
                column += stepX;
            } else if (interceptX >> FRACBITS === column) {
                interceptX = (interceptX + deltaX) | 0;
                row += stepY;
            }
        }
    }

    /**
    The walls that a trace from (x1, y1) to (x2, y2) crosses, from the
    nearest one (P_PathTraverse and P_TraverseIntercepts)
    */
    public wallsAlong(x1: number, y1: number, x2: number, y2: number): ArrayList<number> {
        const fractions = new ArrayList<number>();
        const crossed = new ArrayList<number>();
        this.intercepts(x1, y1, x2, y2, fractions, crossed);
        const along = new ArrayList<number>();
        for (let count = fractions.size(); count > 0; count--) {
            let distance = DoomMapCollision.INT_MAX;
            let nearest = 0;
            for (let i = 0; i < fractions.size(); i++) {
                if (fractions.get(i) < distance) {
                    distance = fractions.get(i);
                    nearest = i;
                }
            }
            if (distance > FixedPointDefs.FRACUNIT) {
                break;
            }
            along.add(crossed.get(nearest));
            fractions.set(nearest, DoomMapCollision.INT_MAX);
        }
        return along;
    }

    /**
    P_PathTraverse with PTR_SlideTraverse: the nearest wall that stops the
    body along a trace, when it is nearer than bestFraction
    */
    private traceSlide(
        body: DoomBody,
        x1: number,
        y1: number,
        x2: number,
        y2: number,
        bestFraction: number[],
        bestWall: number[],
    ): void {
        const fractions = new ArrayList<number>();
        const crossed = new ArrayList<number>();
        this.intercepts(x1, y1, x2, y2, fractions, crossed);
        // The crossed walls from the nearest one, up to the first that stops the
        // body (P_TraverseIntercepts)
        for (let count = fractions.size(); count > 0; count--) {
            let distance = DoomMapCollision.INT_MAX;
            let nearest = 0;
            for (let i = 0; i < fractions.size(); i++) {
                if (fractions.get(i) < distance) {
                    distance = fractions.get(i);
                    nearest = i;
                }
            }
            if (distance > FixedPointDefs.FRACUNIT) {
                return;
            }
            if (this.stopsSlide(body, this.walls.get(crossed.get(nearest)))) {
                if (distance < bestFraction[0]!) {
                    bestFraction[0] = distance;
                    bestWall[0] = crossed.get(nearest);
                }
                return;
            }
            fractions.set(nearest, DoomMapCollision.INT_MAX);
        }
    }

    /**
    P_HitSlideLine: the move along the wall
    */
    private slideAlong(body: DoomBody, wall: DoomWall, moveX: number[], moveY: number[]): void {
        if (wall.getSlope() === DoomPlanarGeometry.HORIZONTAL) {
            moveY[0] = 0;
            return;
        }
        if (wall.getSlope() === DoomPlanarGeometry.VERTICAL) {
            moveX[0] = 0;
            return;
        }
        const line = wall.getLine();
        const side = DoomPlanarGeometry.pointOnLineSide(
            body.getX(),
            body.getY(),
            line.getX(),
            line.getY(),
            line.getDirectionX(),
            line.getDirectionY(),
        );
        let lineAngle = DoomPlanarGeometry.pointToAngle(0, 0, line.getDirectionX(), line.getDirectionY());
        if (side === 1) {
            lineAngle = (lineAngle + LookUpTableTrigonometricDefs.ANG180) >>> 0;
        }
        const moveAngle = DoomPlanarGeometry.pointToAngle(0, 0, moveX[0]!, moveY[0]!);
        let deltaAngle = (moveAngle - lineAngle) >>> 0;
        if (deltaAngle > LookUpTableTrigonometricDefs.ANG180) {
            deltaAngle = (deltaAngle + LookUpTableTrigonometricDefs.ANG180) >>> 0;
        }
        lineAngle = lineAngle >>> LookUpTableTrigonometricDefs.ANGLETOFINESHIFT;
        deltaAngle = deltaAngle >>> LookUpTableTrigonometricDefs.ANGLETOFINESHIFT;
        const moveLength = DoomPlanarGeometry.aproxDistance(moveX[0]!, moveY[0]!);
        const newLength = FixedPoint.fixedMul(moveLength, LookUpTableTrigonometric.getFinecosine()[deltaAngle]!);
        moveX[0] = FixedPoint.fixedMul(newLength, LookUpTableTrigonometric.getFinecosine()[lineAngle]!);
        moveY[0] = FixedPoint.fixedMul(newLength, LookUpTableTrigonometric.finesine[lineAngle]!);
    }

    /// BORROW: `crossingsRef`: valid during the call
    private stairStep(body: DoomBody, crossingsRef: DoomWallCrossings | null): void {
        if (!this.tryMove(body, body.getX(), (body.getY() + body.getMomentumY()) | 0, crossingsRef)) {
            this.tryMove(body, (body.getX() + body.getMomentumX()) | 0, body.getY(), crossingsRef);
        }
    }

    /**
    Moves the body along the walls that stop its momentum, and changes its
    momentum to the one along them
    */
    /// BORROW: `crossingsRef`: valid during the call
    public slideMove(body: DoomBody, crossingsRef: DoomWallCrossings | null = null): void {
        const FRACUNIT = FixedPointDefs.FRACUNIT;
        // Three tries at most, then the moves along the axes
        for (let hitCount = 1; hitCount < 3; hitCount++) {
            const radius = body.getRadius();
            const leadX = body.getMomentumX() > 0 ? (body.getX() + radius) | 0 : (body.getX() - radius) | 0;
            const trailX = body.getMomentumX() > 0 ? (body.getX() - radius) | 0 : (body.getX() + radius) | 0;
            const leadY = body.getMomentumY() > 0 ? (body.getY() + radius) | 0 : (body.getY() - radius) | 0;
            const trailY = body.getMomentumY() > 0 ? (body.getY() - radius) | 0 : (body.getY() + radius) | 0;
            const momentumX = body.getMomentumX();
            const momentumY = body.getMomentumY();
            // The corners of the box that go ahead
            const bestFraction = [FRACUNIT + 1];
            const bestWall = [0];
            this.traceSlide(
                body,
                leadX,
                leadY,
                (leadX + momentumX) | 0,
                (leadY + momentumY) | 0,
                bestFraction,
                bestWall,
            );
            this.traceSlide(
                body,
                trailX,
                leadY,
                (trailX + momentumX) | 0,
                (leadY + momentumY) | 0,
                bestFraction,
                bestWall,
            );
            this.traceSlide(
                body,
                leadX,
                trailY,
                (leadX + momentumX) | 0,
                (trailY + momentumY) | 0,
                bestFraction,
                bestWall,
            );
            if (bestFraction[0] === FRACUNIT + 1) {
                this.stairStep(body, crossingsRef);
                return;
            }
            // Up to the wall, keeping away from it
            let fraction = (bestFraction[0]! - DoomMapCollision.SLIDE_MARGIN) | 0;
            if (fraction > 0) {
                const newX = FixedPoint.fixedMul(momentumX, fraction);
                const newY = FixedPoint.fixedMul(momentumY, fraction);
                if (!this.tryMove(body, (body.getX() + newX) | 0, (body.getY() + newY) | 0, crossingsRef)) {
                    this.stairStep(body, crossingsRef);
                    return;
                }
            }
            // The rest of the move, along the wall
            fraction = (FRACUNIT - ((fraction + DoomMapCollision.SLIDE_MARGIN) | 0)) | 0;
            if (fraction > FRACUNIT) {
                fraction = FRACUNIT;
            }
            if (fraction <= 0) {
                return;
            }
            const moveX = [FixedPoint.fixedMul(momentumX, fraction)];
            const moveY = [FixedPoint.fixedMul(momentumY, fraction)];
            this.slideAlong(body, this.walls.get(bestWall[0]!), moveX, moveY);
            body.setMomentum(moveX[0]!, moveY[0]!);
            if (this.tryMove(body, (body.getX() + moveX[0]!) | 0, (body.getY() + moveY[0]!) | 0, crossingsRef)) {
                return;
            }
        }
        this.stairStep(body, crossingsRef);
    }
}
