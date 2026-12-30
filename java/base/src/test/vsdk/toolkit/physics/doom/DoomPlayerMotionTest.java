package vsdk.toolkit.physics.doom;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomDirectedLine;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineFlag;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomLineSideIndex;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.geometry.doom.DoomMapThing;
import vsdk.toolkit.environment.geometry.doom.DoomPlanarGeometry;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.environment.scene.WalkCommand;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomMapPersistence;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPoint;
import vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometric;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACBITS;
import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACUNIT;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG90;

/**
The tests of DoomPlayerMotion, with their helpers.
*/
class DoomPlayerMotionTest
{
    private static final int WALK = 0x19;
    private static final int RUN = 0x32;

    /**
    The block map of a map, with blocks of 128 units from the origin (0, 0):
    each block lists, after the line 0 as the engine writes it, the lines
    whose box touches the block
    */
    static DoomLineBlockGrid blockMapOf(ArrayList<Vector2Di> vertices, ArrayList<DoomLine> lines, int columns,
                                        int rows)
    {
        ArrayList<Short> words = new ArrayList<Short>();
        words.add((short)0);
        words.add((short)0);
        words.add((short)columns);
        words.add((short)rows);
        for ( int i = 0; i < columns * rows; i++ ) {
            words.add((short)0);
        }
        for ( int row = 0; row < rows; row++ ) {
            for ( int column = 0; column < columns; column++ ) {
                words.set(DoomLineBlockGrid.HEADER_WORDS + row * columns + column, (short)words.size());
                words.add((short)0);
                for ( int i = 0; i < lines.size(); i++ ) {
                    final Vector2Di a = vertices.get(lines.get(i).getStartVertex());
                    final Vector2Di b = vertices.get(lines.get(i).getEndVertex());
                    final int left = a.x() < b.x() ? a.x() : b.x();
                    final int right = a.x() < b.x() ? b.x() : a.x();
                    final int bottom = a.y() < b.y() ? a.y() : b.y();
                    final int top = a.y() < b.y() ? b.y() : a.y();
                    if ( right >= column * 128 && left <= column * 128 + 128 && top >= row * 128 &&
                         bottom <= row * 128 + 128 ) {
                        words.add((short)i);
                    }
                }
                words.add((short)DoomLineBlockGrid.LIST_END);
            }
        }
        return new DoomLineBlockGrid(words);
    }

    /**
    A hall of 1024 x 1024 units split by the two sided line x = 512: the west
    room (sector 0) has its floor at 0 and its ceiling at 256, the east room
    (sector 1) its floor and its ceiling at the heights given
    */
    static DoomMap hall(int eastFloor, int eastCeiling)
    {
        return hall(eastFloor, eastCeiling, true);
    }

    static DoomMap hall(int eastFloor, int eastCeiling, boolean withBlockMap)
    {
        ArrayList<Vector2Di> vertices = new ArrayList<Vector2Di>();
        vertices.add(new Vector2Di(0, 0));
        vertices.add(new Vector2Di(512, 0));
        vertices.add(new Vector2Di(1024, 0));
        vertices.add(new Vector2Di(1024, 1024));
        vertices.add(new Vector2Di(512, 1024));
        vertices.add(new Vector2Di(0, 1024));
        ArrayList<DoomSector> sectors = new ArrayList<DoomSector>();
        sectors.add(new DoomSector(0, 256, "FLOOR", "CEIL", 160, 0, 0));
        sectors.add(new DoomSector(eastFloor, eastCeiling, "FLOOR", "CEIL", 160, 0, 0));
        ArrayList<DoomLineSide> sides = new ArrayList<DoomLineSide>();
        for ( int sector = 0; sector < 2; sector++ ) {
            sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "WALL", sector));
        }
        // The walls look inside, at their right
        ArrayList<DoomLine> lines = new ArrayList<DoomLine>();
        lines.add(new DoomLine(1, 0, DoomLineFlag.BLOCKS.getMask(), 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(2, 1, DoomLineFlag.BLOCKS.getMask(), 0, 0, 1, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(3, 2, DoomLineFlag.BLOCKS.getMask(), 0, 0, 1, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(4, 3, DoomLineFlag.BLOCKS.getMask(), 0, 0, 1, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(5, 4, DoomLineFlag.BLOCKS.getMask(), 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(0, 5, DoomLineFlag.BLOCKS.getMask(), 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(1, 4, DoomLineFlag.TWO_SIDED.getMask(), 0, 0, 1, 0));
        ArrayList<DoomBspLineSegment> segs = new ArrayList<DoomBspLineSegment>();
        segs.add(new DoomBspLineSegment(1, 4, 0x4000, 6, 0, 0));
        segs.add(new DoomBspLineSegment(4, 1, -0x4000, 6, 1, 0));
        ArrayList<DoomBspLeaf> subSectors = new ArrayList<DoomBspLeaf>();
        subSectors.add(new DoomBspLeaf(1, 0));
        subSectors.add(new DoomBspLeaf(1, 1));
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        nodes.add(new DoomBspNode(new Vector2Di(512, 0), new Vector2Di(0, 1024),
            new Bounds2Di(new Vector2Di(512, 0), new Vector2Di(1024, 1024)),
            new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(512, 1024)), 0 | DoomBspNode.LEAF_FLAG,
            1 | DoomBspNode.LEAF_FLAG));
        ArrayList<Integer> rejectBytes = new ArrayList<Integer>();
        return new DoomMap("HALL", new DoomSkyBackground("F_SKY1", "SKY1"), vertices, sectors, sides, lines, segs,
            subSectors, nodes, withBlockMap ? blockMapOf(vertices, lines, 9, 9) : new DoomLineBlockGrid(),
            new DoomSectorReachRejectionTable(2, rejectBytes));
    }

    static double units(int value)
    {
        return value / 65536.0;
    }

    /**
    Moves the player the given tics with the same command
    */
    static void walk(DoomPlayerMotion player, int tics, WalkCommand command)
    {
        for ( int i = 0; i < tics; i++ ) {
            player.tic(command);
        }
    }

    @Test
    void startsOnTheFloorOfItsSectorWithTheViewAtItsEyes()
    {
        // Arrange
        final DoomMap collisionMap = hall(16, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);

        // Action
        final DoomPlayerMotion west = new DoomPlayerMotion(collision, 256, 512, 0);
        final DoomPlayerMotion east = new DoomPlayerMotion(collision, 768, 512, 100);

        // Assert
        expectEq(0, collision.sectorAt(256 << FRACBITS, 512 << FRACBITS));
        expectEq(1, collision.sectorAt(768 << FRACBITS, 512 << FRACBITS));
        expectEq(0, west.getBody().getZ());
        expectEq(41 * FRACUNIT, west.getViewZ());
        expectEq(16 * FRACUNIT, east.getBody().getZ());
        expectEq(57 * FRACUNIT, east.getViewZ());
        // The angles of the things go in steps of 45 degrees
        expectEq(ANG90, east.getBody().getAngle());
    }

    @Test
    void runsAndWalksAtTheSpeedsOfTheEngine()
    {
        // Arrange
        final DoomMap collisionMap = hall(0, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion runner = new DoomPlayerMotion(collision, 32, 512, 0);
        DoomPlayerMotion walker = new DoomPlayerMotion(collision, 32, 512, 0);

        // Action
        walk(runner, 1, new WalkCommand(RUN, 0, 0));
        final int firstStep = runner.getBody().getX() - (32 << FRACBITS);
        walk(runner, 24, new WalkCommand(RUN, 0, 0));
        final int before = runner.getBody().getX();
        walk(runner, 1, new WalkCommand(RUN, 0, 0));
        walk(walker, 40, new WalkCommand(WALK, 0, 0));
        final int walkerBefore = walker.getBody().getX();
        walk(walker, 1, new WalkCommand(WALK, 0, 0));

        // Assert: the first tic moves a thrust of 0x32 * 2048, and each tic
        // thrusts again and keeps 0xe800 / 0x10000 of the speed: the step of the
        // tic n is thrust (1 - f^n) / (1 - f), which tends to 16.67 units running
        // and to 8.33 walking.  The sine of the angle 0 is not 0: the player goes
        // a bit to the north
        expectEq(FixedPoint.fixedMul(RUN * 2048, LookUpTableTrigonometric.getFinecosine()[0]), firstStep);
        final double friction = 0xe800 / 65536.0;
        expectNear(1.5625 * (1 - Math.pow(friction, 26)) / (1 - friction), units(runner.getBody().getX() - before),
            0.05);
        expectNear(0.78125 * (1 - Math.pow(friction, 41)) / (1 - friction),
            units(walker.getBody().getX() - walkerBefore), 0.05);
        expectNear(512.0, units(runner.getBody().getY()), 0.2);
    }

    @Test
    void frictionStopsThePlayerWithoutCommands()
    {
        // Arrange
        final DoomMap collisionMap = hall(0, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, 32, 512, 0);
        walk(player, 10, new WalkCommand(RUN, 0, 0));

        // Action
        walk(player, 70, new WalkCommand(0, 0, 0));

        // Assert
        expectEq(0, player.getBody().getMomentumX());
        expectEq(0, player.getBody().getMomentumY());
        expectEq(41 * FRACUNIT, player.getViewZ());
    }

    @Test
    void turnsWithTheCommands()
    {
        // Arrange
        final DoomMap collisionMap = hall(0, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, 256, 512, 0);

        // Action: 1280 per tic is 7.03 degrees, and 64 tics a quarter of a turn
        walk(player, 64, new WalkCommand(0, 0, 1280));

        // Assert
        expectEq(ANG90, player.getBody().getAngle());
        expectEq(256 * FRACUNIT, player.getBody().getX());
    }

    @Test
    void aWallStopsThePlayerAtItsRadius()
    {
        // Arrange
        final DoomMap collisionMap = hall(0, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, 256, 512, 180);

        // Action
        walk(player, 105, new WalkCommand(RUN, 0, 0));

        // Assert
        expectGe(player.getBody().getX(), 16 * FRACUNIT);
        expectLt(player.getBody().getX(), 18 * FRACUNIT);
        expectTrue(collision.checkPosition(player.getBody().getX(), player.getBody().getY(), DoomPlayerMotion.RADIUS)
            .isFree());
    }

    @Test
    void slidesAlongAWallThatItRunsInto()
    {
        // Arrange: north west, towards the west wall
        final DoomMap collisionMap = hall(0, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, 128, 256, 135);

        // Action
        walk(player, 35, new WalkCommand(RUN, 0, 0));

        // Assert: stopped by the wall, it went on to the north
        expectLt(player.getBody().getX(), 18 * FRACUNIT);
        expectGe(player.getBody().getX(), 16 * FRACUNIT);
        expectGt(player.getBody().getY(), 450 * FRACUNIT);
    }

    @Test
    void climbsAStepOf24UnitsWithASmoothRiseOfTheView()
    {
        // Arrange
        final DoomMap collisionMap = hall(24, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, 448, 512, 0);
        int lowestViewHeight = DoomPlayerMotion.VIEW_HEIGHT;
        int climbedAt = -1;

        // Action
        for ( int tic = 0; tic < 40; tic++ ) {
            player.tic(new WalkCommand(WALK, 0, 0));
            if ( climbedAt < 0 && player.getBody().getZ() == 24 * FRACUNIT ) {
                climbedAt = tic;
            }
            if ( player.getViewHeight() < lowestViewHeight ) {
                lowestViewHeight = player.getViewHeight();
            }
        }
        walk(player, 70, new WalkCommand(0, 0, 0));

        // Assert: the body went up at once, the eyes went down 24 units with it
        // and then rose back to their height
        expectGe(climbedAt, 0);
        expectGt(units(player.getBody().getX()), 512.0);
        expectEq(24 * FRACUNIT, player.getBody().getZ());
        expectNear(41.0 - 24.0, units(lowestViewHeight), 1.0);
        expectEq(DoomPlayerMotion.VIEW_HEIGHT, player.getViewHeight());
        expectEq(65 * FRACUNIT, player.getViewZ());
    }

    @Test
    void aHigherStepOrALowOpeningStopsThePlayer()
    {
        // Arrange
        final DoomMap stepMap = hall(25, 256);
        final DoomMapDynamicState stepState = new DoomMapDynamicState(stepMap);
        final DoomMapCollision step = new DoomMapCollision(stepMap, stepState);
        final DoomMap openingMap = hall(0, 55);
        final DoomMapDynamicState openingState = new DoomMapDynamicState(openingMap);
        final DoomMapCollision opening = new DoomMapCollision(openingMap, openingState);
        DoomPlayerMotion climber = new DoomPlayerMotion(step, 448, 512, 0);
        DoomPlayerMotion crawler = new DoomPlayerMotion(opening, 448, 512, 0);

        // Action
        walk(climber, 35, new WalkCommand(RUN, 0, 0));
        walk(crawler, 35, new WalkCommand(RUN, 0, 0));

        // Assert: they stop before the box of the body crosses the line x = 512
        expectLe(climber.getBody().getX() + DoomPlayerMotion.RADIUS, 512 * FRACUNIT);
        expectGt(climber.getBody().getX() + DoomPlayerMotion.RADIUS, 510 * FRACUNIT);
        expectLe(crawler.getBody().getX() + DoomPlayerMotion.RADIUS, 512 * FRACUNIT);
        expectEq(0, climber.getBody().getZ());
    }

    @Test
    void fallsDownWithGravityAndSquatsOnAHardLanding()
    {
        // Arrange: from the east room, 64 units over the west one
        final DoomMap collisionMap = hall(64, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, 560, 512, 180);
        int ticsInTheAir = 0;
        int lowestViewHeight = DoomPlayerMotion.VIEW_HEIGHT;

        // Action
        for ( int tic = 0; tic < 70; tic++ ) {
            player.tic(new WalkCommand(tic < 10 ? RUN : 0, 0, 0));
            if ( player.getBody().getZ() > player.getBody().getFloorZ() ) {
                ticsInTheAir++;
            }
            if ( player.getViewHeight() < lowestViewHeight ) {
                lowestViewHeight = player.getViewHeight();
            }
        }

        // Assert: 64 units take 10 tics of gravity, and the view goes down
        expectEq(0, player.getBody().getZ());
        expectEq(0, player.getBody().getFloorZ());
        expectGe(ticsInTheAir, 9);
        expectLe(ticsInTheAir, 11);
        expectLt(lowestViewHeight, 40 * FRACUNIT);
        expectEq(DoomPlayerMotion.VIEW_HEIGHT, player.getViewHeight());
    }

    @Test
    void theViewBobsWhileThePlayerWalks()
    {
        // Arrange
        final DoomMap collisionMap = hall(0, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, 32, 512, 0);
        int lowest = 1000 * FRACUNIT;
        int highest = -1000 * FRACUNIT;

        // Action
        for ( int tic = 0; tic < 40; tic++ ) {
            player.tic(new WalkCommand(RUN, 0, 0));
            if ( tic >= 10 ) {
                lowest = player.getViewZ() < lowest ? player.getViewZ() : lowest;
                highest = player.getViewZ() > highest ? player.getViewZ() : highest;
            }
        }

        // Assert: running, the bob is at its top, 16 units, and the eyes go 8
        // units up and down
        expectEq(DoomPlayerMotion.MAXIMUM_BOB, player.getBob());
        expectNear(49.0, units(highest), 0.1);
        expectNear(33.0, units(lowest), 0.1);
    }

    /**
    The player of the first map of a WAD file of the tests runs, steps aside and turns for a minute from its start, and
    never goes through a one sided wall nor under the floor; through the two sided walls or stopped by them
    */
    static void expectThePlayerNeverGoesThroughAWall(String fileName, boolean throughTwoSidedWalls)
        throws IOException
    {
        // Arrange
        final String path = DoomTestWads.pathOf(fileName);
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound(fileName));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final int marker = DoomMapPersistence.findMaps(directory).get(0);
        final DoomMap map = DoomMapPersistence.importMap(in, directory, marker,
            new DoomSkyBackground("F_SKY1", "SKY1"));
        final ArrayList<DoomMapThing> things = DoomMapPersistence.importMapThings(in, directory, marker);
        in.close();
        final DoomMapDynamicState state = new DoomMapDynamicState(map);
        final DoomMapCollision collision = new DoomMapCollision(map, state, throughTwoSidedWalls);
        int[] startX = new int[1];
        int[] startY = new int[1];
        int[] startAngle = new int[1];
        DoomPlayerMotion.startOf(map, things, startX, startY, startAngle);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, startX[0], startY[0], startAngle[0]);
        long moves = 0;
        int crossedWalls = 0;
        int belowTheFloor = 0;

        // Action: runs, steps aside and turns for a minute
        for ( int tic = 0; tic < 35 * 60; tic++ ) {
            final int x = player.getBody().getX();
            final int y = player.getBody().getY();
            player.tic(new WalkCommand(RUN, (tic / 50) % 3 == 0 ? 0x28 : 0, (tic / 35) % 4 == 0 ? 300 : 0));
            final DoomDirectedLine move = new DoomDirectedLine(x, y, player.getBody().getX() - x,
                player.getBody().getY() - y);
            moves += (move.getDirectionX() != 0 || move.getDirectionY() != 0) ? 1 : 0;
            for ( long i = 0; i < collision.getWallCount(); i++ ) {
                final DoomWall wall = collision.getWall(i);
                final DoomDirectedLine line = wall.getLine();
                if ( wall.getBackSector() != DoomWall.NO_SECTOR ||
                     (move.getDirectionX() == 0 && move.getDirectionY() == 0) ) {
                    continue;
                }
                final int from = DoomPlanarGeometry.pointOnDivlineSide(x, y, line);
                final int to = DoomPlanarGeometry.pointOnDivlineSide(x + move.getDirectionX(),
                    y + move.getDirectionY(), line);
                final int start = DoomPlanarGeometry.pointOnDivlineSide(line.getX(), line.getY(), move);
                final int end = DoomPlanarGeometry.pointOnDivlineSide(line.getX() + line.getDirectionX(),
                    line.getY() + line.getDirectionY(), move);
                crossedWalls += (from != to && start != end) ? 1 : 0;
            }
            belowTheFloor += player.getBody().getZ() < player.getBody().getFloorZ() ? 1 : 0;
        }

        // Assert
        expectEq(0, crossedWalls);
        expectEq(0, belowTheFloor);
        expectGt(moves, 35 * 10);
    }

    @Test
    void thePlayerOfE1M1OfTheDoomWadNeverGoesThroughAWall() throws IOException
    {
        expectThePlayerNeverGoesThroughAWall("doom.wad", false);
    }

    @Test
    void thePlayerOfE1M1OfTheSharewareWadNeverGoesThroughAWall() throws IOException
    {
        expectThePlayerNeverGoesThroughAWall("doomShareware.wad", false);
    }

    @Test
    void throughTheTwoSidedWallsThePlayerOfE1M1NeverGoesThroughAOneSidedWall() throws IOException
    {
        expectThePlayerNeverGoesThroughAWall("doom.wad", true);
    }

    private static DoomBody bodyAt(int x, int y)
    {
        return new DoomBody(x << FRACBITS, y << FRACBITS, 0, DoomPlayerMotion.RADIUS, DoomPlayerMotion.HEIGHT, 0,
            256 << FRACBITS);
    }

    @Test
    void given_aBodyThatGoesOverALine_when_moved_then_theCrossingsHearOfItsWallAndSide()
    {
        // The same with the block map and with the list of all the walls
        for ( boolean withBlockMap : new boolean[] { true, false } ) {
            // Arrange
            final DoomMap collisionMap = hall(0, 256, withBlockMap);
            final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
            final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
            DoomBody body = bodyAt(500, 520);
            ArrayList<Integer> walls = new ArrayList<Integer>();
            ArrayList<Integer> sides = new ArrayList<Integer>();
            DoomWallCrossings crossings = (wall, side) -> {
                walls.add(wall);
                sides.add(side);
            };
            final int y = body.getY();

            // Action
            final boolean touches = collision.tryMove(body, 505 << FRACBITS, y, crossings);
            final int crossedByTouching = walls.size();
            final boolean goes = collision.tryMove(body, 520 << FRACBITS, y, crossings);
            final int crossedByGoing = walls.size();
            final boolean comesBack = collision.tryMove(body, 500 << FRACBITS, y, crossings);
            final int crossedByAll = walls.size();
            final boolean intoAWall = collision.tryMove(body, 10 << FRACBITS, y, crossings);

            // Assert
            assertThat(touches && goes && comesBack).isTrue();
            assertThat(intoAWall).isFalse();
            assertThat(body.getX()).isEqualTo(500 << FRACBITS);
            assertThat(crossedByTouching).isZero();
            assertThat(crossedByGoing).isGreaterThan(0);
            assertThat(crossedByAll).isGreaterThan(crossedByGoing);
            assertThat(walls).hasSize(crossedByAll);
            for ( int i = 0; i < walls.size(); i++ ) {
                // The line goes to the north: the west is its left side
                assertThat(walls.get(i)).isEqualTo(6);
                assertThat(sides.get(i)).isEqualTo(i < crossedByGoing ? 1 : 0);
            }
        }
    }

    @Test
    void given_aFloorOrCeilingThatMoves_when_theHeightIsClipped_then_theBodyFollowsIt()
    {
        // Arrange
        final DoomMap collisionMap = hall(0, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomBody standing = bodyAt(256, 512);
        DoomBody inTheAir = bodyAt(256, 512);
        inTheAir.setZ(100 * FRACUNIT);

        // Action
        collisionState.setFloorZ(0, 40 * FRACUNIT);
        collisionState.setCeilingZ(0, 120 * FRACUNIT);
        final boolean standingFits = collision.clipHeight(standing);
        final boolean inTheAirFits = collision.clipHeight(inTheAir);
        final int standingZ = standing.getZ();
        collisionState.setCeilingZ(0, 95 * FRACUNIT);
        final boolean fitsUnderALowCeiling = collision.clipHeight(standing);

        // Assert: the body is 56 units high
        assertThat(standingFits).isTrue();
        assertThat(inTheAirFits).isTrue();
        assertThat(standingZ).isEqualTo(40 * FRACUNIT);
        assertThat(inTheAir.getZ()).isEqualTo((120 - 56) * FRACUNIT);
        assertThat(fitsUnderALowCeiling).isFalse();
    }

    @Test
    void given_walls_when_theirOpeningIsAsked_then_onlyTheTwoSidedOneHasIt()
    {
        // Arrange
        final DoomMap collisionMap = hall(16, 200);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);

        // Action / Assert
        assertThat(collision.getWallCount()).isEqualTo(7);
        assertThat(collision.getOpeningHeight(6)).isEqualTo((200 - 16) * FRACUNIT);
        assertThat(collision.getOpeningHeight(0)).isZero();
    }

    @Test
    void given_aTrace_when_itCrossesTheHall_then_theWallsAreInTheOrderOfTheTrace()
    {
        // Arrange
        final DoomMap collisionMap = hall(0, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        final int y = 512 * FRACUNIT;

        // Action: the starts are on lines of the block map (128 units)
        final ArrayList<Integer> toTheEast = collision.wallsAlong(128 * FRACUNIT, y, 1100 * FRACUNIT, y);
        final ArrayList<Integer> toTheWest = collision.wallsAlong(896 * FRACUNIT, y, -100 * FRACUNIT, y);
        final ArrayList<Integer> inTheRoom = collision.wallsAlong(100 * FRACUNIT, y, 400 * FRACUNIT, y);

        // Assert
        assertThat(toTheEast).containsExactly(6, 2);
        assertThat(toTheWest).containsExactly(6, 5);
        assertThat(inTheRoom).isEmpty();
    }

    @Test
    void given_aPlayerThatRuns_when_teleported_then_staysStillOnTheNewFloorForAWhile()
    {
        // Arrange
        final DoomMap collisionMap = hall(16, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, 256, 512, 0);
        walk(player, 5, new WalkCommand(RUN, 0, 0));

        // Action
        player.teleport(768 * FRACUNIT, 256 * FRACUNIT, ANG90);
        final int viewZ = player.getViewZ();
        walk(player, DoomPlayerMotion.TELEPORT_REACTION_TIME, new WalkCommand(RUN, 0, 0));
        final int yAfterTheReaction = player.getBody().getY();
        walk(player, 1, new WalkCommand(RUN, 0, 0));

        // Assert
        assertThat(viewZ).isEqualTo(57 * FRACUNIT);
        assertThat(player.getBody().getZ()).isEqualTo(16 * FRACUNIT);
        assertThat(player.getBody().getAngle()).isEqualTo(ANG90);
        assertThat(yAfterTheReaction).isEqualTo(256 * FRACUNIT);
        assertThat(player.getBody().getY()).isGreaterThan(yAfterTheReaction);
    }

    @Test
    void given_aCeilingThatComesDown_when_thePlayerIsUnderIt_then_theViewStaysBelowIt()
    {
        // Arrange
        final DoomMap collisionMap = hall(0, 256);
        final DoomMapDynamicState collisionState = new DoomMapDynamicState(collisionMap);
        final DoomMapCollision collision = new DoomMapCollision(collisionMap, collisionState);
        DoomPlayerMotion player = new DoomPlayerMotion(collision, 256, 512, 0);

        // Action
        collisionState.setCeilingZ(0, 40 * FRACUNIT);
        final boolean fits = player.clipHeight();
        walk(player, 1, new WalkCommand(0, 0, 0));

        // Assert
        assertThat(fits).isFalse();
        assertThat(player.getViewZ()).isEqualTo((40 - 4) * FRACUNIT);
    }
}
