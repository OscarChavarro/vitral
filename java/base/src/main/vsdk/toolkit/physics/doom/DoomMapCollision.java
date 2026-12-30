package vsdk.toolkit.physics.doom;

import java.util.ArrayList;

import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACBITS;
import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACUNIT;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG180;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANGLETOFINESHIFT;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomDirectedLine;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineFlag;
import vsdk.toolkit.environment.geometry.doom.DoomLineSideIndex;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.geometry.doom.DoomPlanarGeometry;
import vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPoint;
import vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometric;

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

The output parameters of the C++ port (references) are arrays of one element.
*/
public class DoomMapCollision
{
    // The highest step up that a body climbs
    public static final int MAXIMUM_STEP = 24 * FRACUNIT;

    // The size of a block of the block map, in fixed point: 128 units
    private static final int MAP_BLOCK_SHIFT = FRACBITS + 7;
    private static final int MAP_BLOCK_SIZE = 1 << MAP_BLOCK_SHIFT;
    // From fixed point to the fraction of a block in fixed point
    private static final int MAP_BLOCK_TO_FRACTION = MAP_BLOCK_SHIFT - FRACBITS;
    // The most blocks that a trace crosses
    private static final int MAXIMUM_TRACE_BLOCKS = 64;
    // What a slide keeps away from the wall that stops it
    private static final int SLIDE_MARGIN = 0x800;

    private final DoomMapDynamicState state;
    private final boolean throughTwoSidedWalls;
    private final ArrayList<DoomWall> walls;
    private final ArrayList<Integer> subSectorSectors;
    private final ArrayList<DoomBspNode> nodes;
    private final DoomLineBlockGrid blockMap;

    /**
    The walls of a map: only its one sided lines and the lines that stop by the rules of the engine stop a body
    */
    public DoomMapCollision(DoomMap map, DoomMapDynamicState inState)
    {
        this(map, inState, false);
    }

    /**
    The walls of a map: with inThroughTwoSidedWalls, only its one sided lines
    stop a body
    */
    public DoomMapCollision(DoomMap map, DoomMapDynamicState inState, boolean inThroughTwoSidedWalls)
    {
        state = inState;
        throughTwoSidedWalls = inThroughTwoSidedWalls;
        walls = new ArrayList<DoomWall>();
        subSectorSectors = new ArrayList<Integer>();
        nodes = new ArrayList<DoomBspNode>(map.getNodes());
        blockMap = new DoomLineBlockGrid(map.getLineBlockGrid().getWords());
        final ArrayList<Vector2Di> vertices = map.getVertices();
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            final DoomLine lineDef = map.getLines().get(i);
            final Vector2Di start = vertices.get(lineDef.getStartVertex());
            final Vector2Di end = vertices.get(lineDef.getEndVertex());
            final int x1 = start.x() << FRACBITS;
            final int y1 = start.y() << FRACBITS;
            final int x2 = end.x() << FRACBITS;
            final int y2 = end.y() << FRACBITS;
            final Bounds2Di box = new Bounds2Di(new Vector2Di(x1 < x2 ? x1 : x2, y1 < y2 ? y1 : y2),
                new Vector2Di(x1 < x2 ? x2 : x1, y1 < y2 ? y2 : y1));
            walls.add(new DoomWall(new DoomDirectedLine(x1, y1, x2 - x1, y2 - y1), box,
                DoomPlanarGeometry.slopeOf(x2 - x1, y2 - y1), lineDef.getFlags(),
                sectorOfSide(map, lineDef.getFrontSide()), sectorOfSide(map, lineDef.getBackSide())));
        }
        for ( int i = 0; i < map.getLeaves().size(); i++ ) {
            subSectorSectors.add(map.getLeafSector(i));
        }
    }

    /**
    The sector of a side of a line, or NO_SECTOR when it has no such side
    */
    private static int sectorOfSide(DoomMap map, int side)
    {
        if ( side == DoomLineSideIndex.NO_SIDE.getIndex() || side < 0 || side >= map.getLineSides().size() ) {
            return DoomWall.NO_SECTOR;
        }
        return map.getLineSides().get(side).getSector();
    }

    /**
    Whether a wall crosses a box (the tests of PIT_CheckLine before the ones of
    the openings)
    */
    private static boolean touches(DoomWall wall, Bounds2Di box)
    {
        final Bounds2Di wallBox = wall.getBox();
        if ( box.getMaximum().x() <= wallBox.getMinimum().x() || box.getMinimum().x() >= wallBox.getMaximum().x() ||
             box.getMaximum().y() <= wallBox.getMinimum().y() || box.getMinimum().y() >= wallBox.getMaximum().y() ) {
            return false;
        }
        final DoomDirectedLine line = wall.getLine();
        return DoomPlanarGeometry.boxOnLineSide(box, line.getX(), line.getY(), line.getDirectionX(),
            line.getDirectionY(), wall.getSlope()) == -1;
    }

    public int getFloorZ(int sector)
    {
        return state.getFloorZ(sector);
    }

    public int getCeilingZ(int sector)
    {
        return state.getCeilingZ(sector);
    }

    public long getWallCount()
    {
        return walls.size();
    }

    public DoomWall getWall(long i)
    {
        return walls.get((int)i);
    }

    /**
    The origin of the block map, in fixed point
    */
    private int blockOriginX()
    {
        return blockMap.getOrigin().x() << FRACBITS;
    }

    private int blockOriginY()
    {
        return blockMap.getOrigin().y() << FRACBITS;
    }

    private boolean hasBlock(int column, int row)
    {
        return blockMap.hasHeader() && column >= 0 && row >= 0 && column < blockMap.getColumns() &&
            row < blockMap.getRows();
    }

    /**
    The sector of the sub sector where a point is (R_PointInSubsector)
    */
    public int sectorAt(int x, int y)
    {
        int child = 0;
        if ( nodes.size() == 0 ) {
            child = DoomBspNode.LEAF_FLAG;
        }
        else {
            child = nodes.size() - 1;
        }
        while ( !DoomBspNode.isLeaf(child) ) {
            final DoomBspNode node = nodes.get(child);
            final int side =
                DoomPlanarGeometry.pointOnSide(x, y, node.getPartitionOrigin().x() << FRACBITS,
                    node.getPartitionOrigin().y() << FRACBITS,
                    node.getPartitionDirection().x() << FRACBITS,
                    node.getPartitionDirection().y() << FRACBITS);
            child = node.getChild(side);
        }
        final int subSector = DoomBspNode.indexOf(child);
        if ( subSector >= subSectorSectors.size() ) {
            return DoomWall.NO_SECTOR;
        }
        return subSectorSectors.get(subSector);
    }

    /**
    P_LineOpening: the top, the bottom and the lowest floor of the opening
    of a two sided wall
    */
    private void opening(DoomWall wall, int[] top, int[] bottom, int[] lowFloor)
    {
        final int front = wall.getFrontSector();
        final int back = wall.getBackSector();
        top[0] = state.getCeilingZ(front) < state.getCeilingZ(back) ? state.getCeilingZ(front) :
            state.getCeilingZ(back);
        if ( state.getFloorZ(front) > state.getFloorZ(back) ) {
            bottom[0] = state.getFloorZ(front);
            lowFloor[0] = state.getFloorZ(back);
        }
        else {
            bottom[0] = state.getFloorZ(back);
            lowFloor[0] = state.getFloorZ(front);
        }
    }

    /**
    PIT_CheckLine for the player: false when the wall stops the box
    */
    private boolean checkWall(DoomWall wall, Bounds2Di box, int[] floorZ, int[] ceilingZ, int[] dropOffZ)
    {
        final Bounds2Di wallBox = wall.getBox();
        if ( box.getMaximum().x() <= wallBox.getMinimum().x() || box.getMinimum().x() >= wallBox.getMaximum().x() ||
             box.getMaximum().y() <= wallBox.getMinimum().y() || box.getMinimum().y() >= wallBox.getMaximum().y() ) {
            return true;
        }
        final DoomDirectedLine line = wall.getLine();
        if ( DoomPlanarGeometry.boxOnLineSide(box, line.getX(), line.getY(), line.getDirectionX(),
                 line.getDirectionY(), wall.getSlope()) != -1 ) {
            return true;
        }
        // A one sided line, or a line that blocks everything
        if ( wall.getBackSector() == DoomWall.NO_SECTOR || wall.getFrontSector() == DoomWall.NO_SECTOR ) {
            return false;
        }
        if ( throughTwoSidedWalls ) {
            return true; // a wall with a sector behind it neither stops nor clips, even when it blocks
        }
        if ( DoomLineFlag.BLOCKS.isIn(wall.getFlags()) ) {
            return false;
        }
        int[] top = new int[1];
        int[] bottom = new int[1];
        int[] lowFloor = new int[1];
        opening(wall, top, bottom, lowFloor);
        if ( top[0] < ceilingZ[0] ) {
            ceilingZ[0] = top[0];
        }
        if ( bottom[0] > floorZ[0] ) {
            floorZ[0] = bottom[0];
        }
        if ( lowFloor[0] < dropOffZ[0] ) {
            dropOffZ[0] = lowFloor[0];
        }
        return true;
    }

    /**
    What a body of the given radius finds at a position
    */
    public DoomPlacement checkPosition(int x, int y, int radius)
    {
        return place(x, y, radius, null);
    }

    /**
    P_CheckPosition, adding to touched (when it is not null) the walls that
    the box touches and do not stop it
    */
    /// BORROW: `touchedRef`: valid during the call.
    private DoomPlacement place(int x, int y, int radius, ArrayList<Integer> touchedRef)
    {
        final Bounds2Di box = new Bounds2Di(new Vector2Di(x - radius, y - radius),
            new Vector2Di(x + radius, y + radius));
        final int sector = sectorAt(x, y);
        int[] floorZ = {sector == DoomWall.NO_SECTOR ? 0 : state.getFloorZ(sector)};
        int[] ceilingZ = {sector == DoomWall.NO_SECTOR ? 0 : state.getCeilingZ(sector)};
        int[] dropOffZ = {floorZ[0]};
        if ( !blockMap.hasHeader() ) {
            for ( int i = 0; i < walls.size(); i++ ) {
                if ( !checkWall(walls.get(i), box, floorZ, ceilingZ, dropOffZ) ) {
                    return new DoomPlacement(false, floorZ[0], ceilingZ[0], dropOffZ[0]);
                }
                if ( touchedRef != null && touches(walls.get(i), box) ) {
                    touchedRef.add(i);
                }
            }
            return new DoomPlacement(true, floorZ[0], ceilingZ[0], dropOffZ[0]);
        }
        final int left = (box.getMinimum().x() - blockOriginX()) >> MAP_BLOCK_SHIFT;
        final int right = (box.getMaximum().x() - blockOriginX()) >> MAP_BLOCK_SHIFT;
        final int bottom = (box.getMinimum().y() - blockOriginY()) >> MAP_BLOCK_SHIFT;
        final int top = (box.getMaximum().y() - blockOriginY()) >> MAP_BLOCK_SHIFT;
        final ArrayList<Short> words = blockMap.getWords();
        for ( int column = left; column <= right; column++ ) {
            for ( int row = bottom; row <= top; row++ ) {
                if ( !hasBlock(column, row) ) {
                    continue;
                }
                // As the engine, the list starts with the line 0
                for ( int k = blockMap.getListOffset(column, row);
                      k < words.size() && words.get(k) != DoomLineBlockGrid.LIST_END; k++ ) {
                    final int wall = words.get(k) & 0xFFFF;
                    if ( wall >= walls.size() ) {
                        continue;
                    }
                    if ( !checkWall(walls.get(wall), box, floorZ, ceilingZ, dropOffZ) ) {
                        return new DoomPlacement(false, floorZ[0], ceilingZ[0], dropOffZ[0]);
                    }
                    if ( touchedRef != null && touches(walls.get(wall), box) ) {
                        touchedRef.add(wall);
                    }
                }
            }
        }
        return new DoomPlacement(true, floorZ[0], ceilingZ[0], dropOffZ[0]);
    }

    /**
    Moves the body to a position when it fits there; false when it stays
    */
    public boolean tryMove(DoomBody body, int x, int y)
    {
        return tryMove(body, x, y, null);
    }

    /**
    Moves the body to a position when it fits there; false when it stays.
    The crossings, when they are not null, hear of the walls crossed
    */
    /// BORROW: `crossingsRef`: valid during the call.
    public boolean tryMove(DoomBody body, int x, int y, DoomWallCrossings crossingsRef)
    {
        ArrayList<Integer> touched = new ArrayList<Integer>();
        final DoomPlacement placement = place(x, y, body.getRadius(), crossingsRef == null ? null : touched);
        if ( !placement.isFree() ) {
            return false;
        }
        int ceilingZ = placement.getCeilingZ();
        if ( throughTwoSidedWalls ) {
            // Any step and any opening: the body stands on the floor of the sector, with room under its ceiling
            if ( ceilingZ < placement.getFloorZ() + body.getHeight() ) {
                ceilingZ = placement.getFloorZ() + body.getHeight();
            }
        }
        else if ( placement.getCeilingZ() - placement.getFloorZ() < body.getHeight() ) {
            return false; // it does not fit
        }
        else if ( placement.getCeilingZ() - body.getZ() < body.getHeight() ) {
            return false; // it must lower itself to fit
        }
        else if ( placement.getFloorZ() - body.getZ() > MAXIMUM_STEP ) {
            return false; // too big a step up
        }
        // The player may go down any drop
        final int oldX = body.getX();
        final int oldY = body.getY();
        body.moveTo(x, y, placement.getFloorZ(), ceilingZ);

        // The walls crossed, from the last one touched
        for ( int i = touched.size() - 1; i >= 0; i-- ) {
            final DoomDirectedLine line = walls.get(touched.get(i)).getLine();
            final int side = DoomPlanarGeometry.pointOnLineSide(body.getX(), body.getY(), line.getX(), line.getY(),
                line.getDirectionX(), line.getDirectionY());
            final int oldSide = DoomPlanarGeometry.pointOnLineSide(oldX, oldY, line.getX(), line.getY(),
                line.getDirectionX(), line.getDirectionY());
            if ( side != oldSide ) {
                crossingsRef.crossWall(touched.get(i), oldSide);
            }
        }
        return true;
    }

    /**
    P_ThingHeightClip, after a floor or a ceiling moved: the floor and the
    ceiling where the body is, with the body on its floor when it stood on
    it, or else under its ceiling; false when the body does not fit there
    */
    public boolean clipHeight(DoomBody body)
    {
        final boolean onFloor = body.getZ() == body.getFloorZ();
        final DoomPlacement placement = checkPosition(body.getX(), body.getY(), body.getRadius());
        body.moveTo(body.getX(), body.getY(), placement.getFloorZ(), placement.getCeilingZ());
        if ( onFloor ) {
            body.setZ(body.getFloorZ());
        }
        else if ( body.getZ() + body.getHeight() > body.getCeilingZ() ) {
            body.setZ(body.getCeilingZ() - body.getHeight());
        }
        return body.getCeilingZ() - body.getFloorZ() >= body.getHeight();
    }

    /**
    The height of the opening of a wall (P_LineOpening), 0 for a one sided
    wall
    */
    public int getOpeningHeight(int wall)
    {
        final DoomWall line = walls.get(wall);
        if ( line.getBackSector() == DoomWall.NO_SECTOR || line.getFrontSector() == DoomWall.NO_SECTOR ) {
            return 0;
        }
        int[] top = new int[1];
        int[] bottom = new int[1];
        int[] lowFloor = new int[1];
        opening(line, top, bottom, lowFloor);
        return top[0] - bottom[0];
    }

    /**
    Whether the body stops at a wall crossed by its slide
    */
    private boolean stopsSlide(DoomBody body, DoomWall wall)
    {
        if ( !DoomLineFlag.TWO_SIDED.isIn(wall.getFlags()) ) {
            final DoomDirectedLine line = wall.getLine();
            // The body slides along the back of a one sided line
            return DoomPlanarGeometry.pointOnLineSide(body.getX(), body.getY(), line.getX(), line.getY(),
                line.getDirectionX(), line.getDirectionY()) == 0;
        }
        if ( wall.getBackSector() == DoomWall.NO_SECTOR || wall.getFrontSector() == DoomWall.NO_SECTOR ) {
            return true; // no opening
        }
        if ( throughTwoSidedWalls ) {
            return false;
        }
        int[] top = new int[1];
        int[] bottom = new int[1];
        int[] lowFloor = new int[1];
        opening(wall, top, bottom, lowFloor);
        return top[0] - bottom[0] < body.getHeight() || top[0] - body.getZ() < body.getHeight() ||
            bottom[0] - body.getZ() > MAXIMUM_STEP;
    }

    /**
    P_PathTraverse: the walls that a trace crosses, with the fractions of
    the trace where it crosses them
    */
    private void intercepts(int x1, int y1, int x2, int y2, ArrayList<Integer> fractions,
                            ArrayList<Integer> crossed)
    {
        // Do not start exactly on a line of the block map
        if ( ((x1 - blockOriginX()) & (MAP_BLOCK_SIZE - 1)) == 0 ) {
            x1 += FRACUNIT;
        }
        if ( ((y1 - blockOriginY()) & (MAP_BLOCK_SIZE - 1)) == 0 ) {
            y1 += FRACUNIT;
        }
        final DoomDirectedLine trace = new DoomDirectedLine(x1, y1, x2 - x1, y2 - y1);
        ArrayList<Boolean> visited = new ArrayList<Boolean>();
        for ( int i = 0; i < walls.size(); i++ ) {
            visited.add(false);
        }
        // The walls that the trace crosses, block by block (P_PathTraverse)
        x1 -= blockOriginX();
        y1 -= blockOriginY();
        x2 -= blockOriginX();
        y2 -= blockOriginY();
        final int blockX1 = x1 >> MAP_BLOCK_SHIFT;
        final int blockY1 = y1 >> MAP_BLOCK_SHIFT;
        final int blockX2 = x2 >> MAP_BLOCK_SHIFT;
        final int blockY2 = y2 >> MAP_BLOCK_SHIFT;
        int stepX;
        int stepY;
        int partial;
        int deltaX;
        int deltaY;
        if ( blockX2 > blockX1 ) {
            stepX = 1;
            partial = FRACUNIT - ((x1 >> MAP_BLOCK_TO_FRACTION) & (FRACUNIT - 1));
            deltaY = FixedPoint.fixedDiv(y2 - y1, Math.abs(x2 - x1));
        }
        else if ( blockX2 < blockX1 ) {
            stepX = -1;
            partial = (x1 >> MAP_BLOCK_TO_FRACTION) & (FRACUNIT - 1);
            deltaY = FixedPoint.fixedDiv(y2 - y1, Math.abs(x2 - x1));
        }
        else {
            stepX = 0;
            partial = FRACUNIT;
            deltaY = 256 * FRACUNIT;
        }
        int interceptY = (y1 >> MAP_BLOCK_TO_FRACTION) + FixedPoint.fixedMul(partial, deltaY);
        if ( blockY2 > blockY1 ) {
            stepY = 1;
            partial = FRACUNIT - ((y1 >> MAP_BLOCK_TO_FRACTION) & (FRACUNIT - 1));
            deltaX = FixedPoint.fixedDiv(x2 - x1, Math.abs(y2 - y1));
        }
        else if ( blockY2 < blockY1 ) {
            stepY = -1;
            partial = (y1 >> MAP_BLOCK_TO_FRACTION) & (FRACUNIT - 1);
            deltaX = FixedPoint.fixedDiv(x2 - x1, Math.abs(y2 - y1));
        }
        else {
            stepY = 0;
            partial = FRACUNIT;
            deltaX = 256 * FRACUNIT;
        }
        int interceptX = (x1 >> MAP_BLOCK_TO_FRACTION) + FixedPoint.fixedMul(partial, deltaX);
        int column = blockX1;
        int row = blockY1;
        final ArrayList<Short> words = blockMap.getWords();
        for ( int count = 0; count < MAXIMUM_TRACE_BLOCKS; count++ ) {
            if ( hasBlock(column, row) ) {
                for ( int k = blockMap.getListOffset(column, row);
                      k < words.size() && words.get(k) != DoomLineBlockGrid.LIST_END; k++ ) {
                    final int index = words.get(k) & 0xFFFF;
                    if ( index >= walls.size() || visited.get(index) ) {
                        continue;
                    }
                    visited.set(index, true);
                    final DoomDirectedLine line = walls.get(index).getLine();
                    int side1;
                    int side2;
                    final int endX = line.getX() + line.getDirectionX();
                    final int endY = line.getY() + line.getDirectionY();
                    final int traceEndX = trace.getX() + trace.getDirectionX();
                    final int traceEndY = trace.getY() + trace.getDirectionY();
                    if ( trace.getDirectionX() > FRACUNIT * 16 || trace.getDirectionY() > FRACUNIT * 16 ||
                         trace.getDirectionX() < -FRACUNIT * 16 || trace.getDirectionY() < -FRACUNIT * 16 ) {
                        side1 = DoomPlanarGeometry.pointOnDivlineSide(line.getX(), line.getY(), trace);
                        side2 = DoomPlanarGeometry.pointOnDivlineSide(endX, endY, trace);
                    }
                    else {
                        side1 = DoomPlanarGeometry.pointOnLineSide(trace.getX(), trace.getY(), line.getX(),
                            line.getY(), line.getDirectionX(), line.getDirectionY());
                        side2 = DoomPlanarGeometry.pointOnLineSide(traceEndX, traceEndY, line.getX(), line.getY(),
                            line.getDirectionX(), line.getDirectionY());
                    }
                    if ( side1 == side2 ) {
                        continue; // the line is not crossed
                    }
                    final int fraction = DoomPlanarGeometry.interceptVector(trace, line);
                    if ( fraction < 0 ) {
                        continue; // behind the start
                    }
                    fractions.add(fraction);
                    crossed.add(index);
                }
            }
            if ( column == blockX2 && row == blockY2 ) {
                break;
            }
            if ( (interceptY >> FRACBITS) == row ) {
                interceptY += deltaY;
                column += stepX;
            }
            else if ( (interceptX >> FRACBITS) == column ) {
                interceptX += deltaX;
                row += stepY;
            }
        }
    }

    /**
    The walls that a trace from (x1, y1) to (x2, y2) crosses, from the
    nearest one (P_PathTraverse and P_TraverseIntercepts)
    */
    public ArrayList<Integer> wallsAlong(int x1, int y1, int x2, int y2)
    {
        ArrayList<Integer> fractions = new ArrayList<Integer>();
        ArrayList<Integer> crossed = new ArrayList<Integer>();
        intercepts(x1, y1, x2, y2, fractions, crossed);
        ArrayList<Integer> along = new ArrayList<Integer>();
        for ( int count = fractions.size(); count > 0; count-- ) {
            int distance = Integer.MAX_VALUE;
            int nearest = 0;
            for ( int i = 0; i < fractions.size(); i++ ) {
                if ( fractions.get(i) < distance ) {
                    distance = fractions.get(i);
                    nearest = i;
                }
            }
            if ( distance > FRACUNIT ) {
                break;
            }
            along.add(crossed.get(nearest));
            fractions.set(nearest, Integer.MAX_VALUE);
        }
        return along;
    }

    /**
    P_PathTraverse with PTR_SlideTraverse: the nearest wall that stops the
    body along a trace, when it is nearer than bestFraction
    */
    private void traceSlide(DoomBody body, int x1, int y1, int x2, int y2, int[] bestFraction, int[] bestWall)
    {
        ArrayList<Integer> fractions = new ArrayList<Integer>();
        ArrayList<Integer> crossed = new ArrayList<Integer>();
        intercepts(x1, y1, x2, y2, fractions, crossed);

        // The crossed walls from the nearest one, up to the first that stops the
        // body (P_TraverseIntercepts)
        for ( int count = fractions.size(); count > 0; count-- ) {
            int distance = Integer.MAX_VALUE;
            int nearest = 0;
            for ( int i = 0; i < fractions.size(); i++ ) {
                if ( fractions.get(i) < distance ) {
                    distance = fractions.get(i);
                    nearest = i;
                }
            }
            if ( distance > FRACUNIT ) {
                return;
            }
            if ( stopsSlide(body, walls.get(crossed.get(nearest))) ) {
                if ( distance < bestFraction[0] ) {
                    bestFraction[0] = distance;
                    bestWall[0] = crossed.get(nearest);
                }
                return;
            }
            fractions.set(nearest, Integer.MAX_VALUE);
        }
    }

    /**
    P_HitSlideLine: the move along the wall
    */
    private void slideAlong(DoomBody body, DoomWall wall, int[] moveX, int[] moveY)
    {
        if ( wall.getSlope() == DoomPlanarGeometry.HORIZONTAL ) {
            moveY[0] = 0;
            return;
        }
        if ( wall.getSlope() == DoomPlanarGeometry.VERTICAL ) {
            moveX[0] = 0;
            return;
        }
        final DoomDirectedLine line = wall.getLine();
        final int side = DoomPlanarGeometry.pointOnLineSide(body.getX(), body.getY(), line.getX(), line.getY(),
            line.getDirectionX(), line.getDirectionY());
        int lineAngle = DoomPlanarGeometry.pointToAngle(0, 0, line.getDirectionX(), line.getDirectionY());
        if ( side == 1 ) {
            lineAngle += ANG180;
        }
        final int moveAngle = DoomPlanarGeometry.pointToAngle(0, 0, moveX[0], moveY[0]);
        int deltaAngle = moveAngle - lineAngle;
        if ( Integer.compareUnsigned(deltaAngle, ANG180) > 0 ) {
            deltaAngle += ANG180;
        }
        lineAngle >>>= ANGLETOFINESHIFT;
        deltaAngle >>>= ANGLETOFINESHIFT;
        final int moveLength = DoomPlanarGeometry.aproxDistance(moveX[0], moveY[0]);
        final int newLength = FixedPoint.fixedMul(moveLength, LookUpTableTrigonometric.getFinecosine()[deltaAngle]);
        moveX[0] = FixedPoint.fixedMul(newLength, LookUpTableTrigonometric.getFinecosine()[lineAngle]);
        moveY[0] = FixedPoint.fixedMul(newLength, LookUpTableTrigonometric.finesine[lineAngle]);
    }

    /// BORROW: `crossingsRef`: valid during the call.
    private void stairStep(DoomBody body, DoomWallCrossings crossingsRef)
    {
        if ( !tryMove(body, body.getX(), body.getY() + body.getMomentumY(), crossingsRef) ) {
            tryMove(body, body.getX() + body.getMomentumX(), body.getY(), crossingsRef);
        }
    }

    /**
    Moves the body along the walls that stop its momentum, and changes its
    momentum to the one along them
    */
    public void slideMove(DoomBody body)
    {
        slideMove(body, null);
    }

    /**
    Moves the body along the walls that stop its momentum, and changes its
    momentum to the one along them. The crossings, when they are not null,
    hear of the walls crossed
    */
    /// BORROW: `crossingsRef`: valid during the call.
    public void slideMove(DoomBody body, DoomWallCrossings crossingsRef)
    {
        // Three tries at most, then the moves along the axes
        for ( int hitCount = 1; hitCount < 3; hitCount++ ) {
            final int radius = body.getRadius();
            final int leadX = body.getMomentumX() > 0 ? body.getX() + radius : body.getX() - radius;
            final int trailX = body.getMomentumX() > 0 ? body.getX() - radius : body.getX() + radius;
            final int leadY = body.getMomentumY() > 0 ? body.getY() + radius : body.getY() - radius;
            final int trailY = body.getMomentumY() > 0 ? body.getY() - radius : body.getY() + radius;
            final int momentumX = body.getMomentumX();
            final int momentumY = body.getMomentumY();

            // The corners of the box that go ahead
            int[] bestFraction = {FRACUNIT + 1};
            int[] bestWall = {0};
            traceSlide(body, leadX, leadY, leadX + momentumX, leadY + momentumY, bestFraction, bestWall);
            traceSlide(body, trailX, leadY, trailX + momentumX, leadY + momentumY, bestFraction, bestWall);
            traceSlide(body, leadX, trailY, leadX + momentumX, trailY + momentumY, bestFraction, bestWall);
            if ( bestFraction[0] == FRACUNIT + 1 ) {
                stairStep(body, crossingsRef);
                return;
            }

            // Up to the wall, keeping away from it
            bestFraction[0] -= SLIDE_MARGIN;
            if ( bestFraction[0] > 0 ) {
                final int newX = FixedPoint.fixedMul(momentumX, bestFraction[0]);
                final int newY = FixedPoint.fixedMul(momentumY, bestFraction[0]);
                if ( !tryMove(body, body.getX() + newX, body.getY() + newY, crossingsRef) ) {
                    stairStep(body, crossingsRef);
                    return;
                }
            }

            // The rest of the move, along the wall
            bestFraction[0] = FRACUNIT - (bestFraction[0] + SLIDE_MARGIN);
            if ( bestFraction[0] > FRACUNIT ) {
                bestFraction[0] = FRACUNIT;
            }
            if ( bestFraction[0] <= 0 ) {
                return;
            }
            int[] moveX = {FixedPoint.fixedMul(momentumX, bestFraction[0])};
            int[] moveY = {FixedPoint.fixedMul(momentumY, bestFraction[0])};
            slideAlong(body, walls.get(bestWall[0]), moveX, moveY);
            body.setMomentum(moveX[0], moveY[0]);
            if ( tryMove(body, body.getX() + moveX[0], body.getY() + moveY[0], crossingsRef) ) {
                return;
            }
        }
        stairStep(body, crossingsRef);
    }
}
