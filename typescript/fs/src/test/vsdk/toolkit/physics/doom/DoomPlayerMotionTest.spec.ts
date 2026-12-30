// Translation of cpp/base/src/test/vsdk/toolkit/physics/doom/DoomPlayerMotionTest.cpp
import { describe, it, type TestContext } from "vitest";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Bounds2Di } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di";
import { Vector2Di } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector2Di";
import { DoomBspLeaf } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspLeaf";
import { DoomBspLineSegment } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment";
import { DoomBspNode } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspNode";
import { DoomDirectedLine } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomDirectedLine";
import { DoomLine } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLine";
import { DoomLineBlockGrid } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid";
import { DoomLineFlag } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineFlag";
import { DoomLineSide } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineSide";
import { DoomLineSideIndex } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex";
import { DoomMap } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomMap";
import { DoomMapDynamicState } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState";
import { DoomPlanarGeometry } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomPlanarGeometry";
import { DoomSector } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSector";
import { DoomSectorReachRejectionTable } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import { WalkCommand } from "@vitral/base/vsdk/toolkit/environment/scene/WalkCommand";
import { DoomMapPersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/DoomMapPersistence";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { FixedPoint } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPoint";
import { FixedPointDefs } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs";
import { LookUpTableTrigonometric } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometric";
import { LookUpTableTrigonometricDefs } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs";
import { DoomMapCollision } from "@vitral/base/vsdk/toolkit/physics/doom/DoomMapCollision";
import { DoomPlayerMotion } from "@vitral/base/vsdk/toolkit/physics/doom/DoomPlayerMotion";
import { DoomWall } from "@vitral/base/vsdk/toolkit/physics/doom/DoomWall";
import {
    expectEq,
    expectGe,
    expectGt,
    expectLe,
    expectLt,
    expectNear,
    expectTrue,
} from "../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../io/geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomPlayerMotion, with their helpers. They live in `@vitral/fs`
because some of them read the WAD files of the tests. The C++ `angle_t` is
unsigned: `>>> 0` here.
*/
describe("DoomPlayerMotionTest", () => {
    const FRACBITS = FixedPointDefs.FRACBITS;
    const FRACUNIT = FixedPointDefs.FRACUNIT;
    const ANG90 = LookUpTableTrigonometricDefs.ANG90;
    const WALK = 0x19;
    const RUN = 0x32;

    /**
    The block map of a map, with blocks of 128 units from the origin (0, 0):
    each block lists, after the line 0 as the engine writes it, the lines
    whose box touches the block. The C++ `short` words are kept in 16 bits.
    */
    const blockMapOf = (
        vertices: ArrayList<Vector2Di>,
        lines: ArrayList<DoomLine>,
        columns: number,
        rows: number,
    ): DoomLineBlockGrid => {
        const words = new ArrayList<number>();
        words.add(0);
        words.add(0);
        words.add((columns << 16) >> 16);
        words.add((rows << 16) >> 16);
        for (let i = 0; i < columns * rows; i++) {
            words.add(0);
        }
        for (let row = 0; row < rows; row++) {
            for (let column = 0; column < columns; column++) {
                words.set(DoomLineBlockGrid.HEADER_WORDS + row * columns + column, (words.size() << 16) >> 16);
                words.add(0);
                for (let i = 0; i < lines.size(); i++) {
                    const a = vertices.get(lines.get(i).getStartVertex());
                    const b = vertices.get(lines.get(i).getEndVertex());
                    const left = a.x() < b.x() ? a.x() : b.x();
                    const right = a.x() < b.x() ? b.x() : a.x();
                    const bottom = a.y() < b.y() ? a.y() : b.y();
                    const top = a.y() < b.y() ? b.y() : a.y();
                    if (
                        right >= column * 128 &&
                        left <= column * 128 + 128 &&
                        top >= row * 128 &&
                        bottom <= row * 128 + 128
                    ) {
                        words.add((i << 16) >> 16);
                    }
                }
                words.add(DoomLineBlockGrid.LIST_END);
            }
        }
        return new DoomLineBlockGrid(words);
    };

    /**
    A hall of 1024 x 1024 units split by the two sided line x = 512: the west
    room (sector 0) has its floor at 0 and its ceiling at 256, the east room
    (sector 1) its floor and its ceiling at the heights given
    */
    const hall = (eastFloor: number, eastCeiling: number): DoomMap => {
        const vertices = new ArrayList<Vector2Di>();
        vertices.add(new Vector2Di(0, 0));
        vertices.add(new Vector2Di(512, 0));
        vertices.add(new Vector2Di(1024, 0));
        vertices.add(new Vector2Di(1024, 1024));
        vertices.add(new Vector2Di(512, 1024));
        vertices.add(new Vector2Di(0, 1024));
        const sectors = new ArrayList<DoomSector>();
        sectors.add(new DoomSector(0, 256, "FLOOR", "CEIL", 160, 0, 0));
        sectors.add(new DoomSector(eastFloor, eastCeiling, "FLOOR", "CEIL", 160, 0, 0));
        const sides = new ArrayList<DoomLineSide>();
        for (let sector = 0; sector < 2; sector++) {
            sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "WALL", sector));
        }
        // The walls look inside, at their right
        const lines = new ArrayList<DoomLine>();
        lines.add(new DoomLine(1, 0, DoomLineFlag.BLOCKS.getMask(), 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(2, 1, DoomLineFlag.BLOCKS.getMask(), 0, 0, 1, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(3, 2, DoomLineFlag.BLOCKS.getMask(), 0, 0, 1, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(4, 3, DoomLineFlag.BLOCKS.getMask(), 0, 0, 1, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(5, 4, DoomLineFlag.BLOCKS.getMask(), 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(0, 5, DoomLineFlag.BLOCKS.getMask(), 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
        lines.add(new DoomLine(1, 4, DoomLineFlag.TWO_SIDED.getMask(), 0, 0, 1, 0));
        const segs = new ArrayList<DoomBspLineSegment>();
        segs.add(new DoomBspLineSegment(1, 4, 0x4000, 6, 0, 0));
        segs.add(new DoomBspLineSegment(4, 1, -0x4000, 6, 1, 0));
        const subSectors = new ArrayList<DoomBspLeaf>();
        subSectors.add(new DoomBspLeaf(1, 0));
        subSectors.add(new DoomBspLeaf(1, 1));
        const nodes = new ArrayList<DoomBspNode>();
        nodes.add(
            new DoomBspNode(
                new Vector2Di(512, 0),
                new Vector2Di(0, 1024),
                new Bounds2Di(new Vector2Di(512, 0), new Vector2Di(1024, 1024)),
                new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(512, 1024)),
                0 | DoomBspNode.LEAF_FLAG,
                1 | DoomBspNode.LEAF_FLAG,
            ),
        );
        const rejectBytes = new ArrayList<number>();
        return new DoomMap(
            "HALL",
            new DoomSkyBackground("F_SKY1", "SKY1"),
            vertices,
            sectors,
            sides,
            lines,
            segs,
            subSectors,
            nodes,
            blockMapOf(vertices, lines, 9, 9),
            new DoomSectorReachRejectionTable(2, rejectBytes),
        );
    };

    const units = (value: number): number => {
        return value / 65536.0;
    };

    /**
    Moves the player the given tics with the same command
    */
    const walk = (player: DoomPlayerMotion, tics: number, command: WalkCommand): void => {
        for (let i = 0; i < tics; i++) {
            player.tic(command);
        }
    };

    it("StartsOnTheFloorOfItsSectorWithTheViewAtItsEyes", () => {
        // Arrange
        const collisionMap = hall(16, 256);
        const collisionState = new DoomMapDynamicState(collisionMap);
        const collision = new DoomMapCollision(collisionMap, collisionState);

        // Action
        const west = new DoomPlayerMotion(collision, 256, 512, 0);
        const east = new DoomPlayerMotion(collision, 768, 512, 100);

        // Assert
        expectEq(0, collision.sectorAt(256 << FRACBITS, 512 << FRACBITS));
        expectEq(1, collision.sectorAt(768 << FRACBITS, 512 << FRACBITS));
        expectEq(0, west.getBody().getZ());
        expectEq(41 * FRACUNIT, west.getViewZ());
        expectEq(16 * FRACUNIT, east.getBody().getZ());
        expectEq(57 * FRACUNIT, east.getViewZ());
        // The angles of the things go in steps of 45 degrees
        expectEq(ANG90 >>> 0, east.getBody().getAngle());
    });

    it("RunsAndWalksAtTheSpeedsOfTheEngine", () => {
        // Arrange
        const collisionMap = hall(0, 256);
        const collisionState = new DoomMapDynamicState(collisionMap);
        const collision = new DoomMapCollision(collisionMap, collisionState);
        const runner = new DoomPlayerMotion(collision, 32, 512, 0);
        const walker = new DoomPlayerMotion(collision, 32, 512, 0);

        // Action
        walk(runner, 1, new WalkCommand(RUN, 0, 0));
        const firstStep = (runner.getBody().getX() - (32 << FRACBITS)) | 0;
        walk(runner, 24, new WalkCommand(RUN, 0, 0));
        const before = runner.getBody().getX();
        walk(runner, 1, new WalkCommand(RUN, 0, 0));
        walk(walker, 40, new WalkCommand(WALK, 0, 0));
        const walkerBefore = walker.getBody().getX();
        walk(walker, 1, new WalkCommand(WALK, 0, 0));

        // Assert: the first tic moves a thrust of 0x32 * 2048, and each tic
        // thrusts again and keeps 0xe800 / 0x10000 of the speed: the step of the
        // tic n is thrust (1 - f^n) / (1 - f), which tends to 16.67 units running
        // and to 8.33 walking.  The sine of the angle 0 is not 0: the player goes
        // a bit to the north
        expectEq(FixedPoint.fixedMul(RUN * 2048, LookUpTableTrigonometric.getFinecosine()[0]!), firstStep);
        const friction = 0xe800 / 65536.0;
        expectNear(
            (1.5625 * (1 - Math.pow(friction, 26))) / (1 - friction),
            units(runner.getBody().getX() - before),
            0.05,
        );
        expectNear(
            (0.78125 * (1 - Math.pow(friction, 41))) / (1 - friction),
            units(walker.getBody().getX() - walkerBefore),
            0.05,
        );
        expectNear(512.0, units(runner.getBody().getY()), 0.2);
    });

    it("FrictionStopsThePlayerWithoutCommands", () => {
        // Arrange
        const collisionMap = hall(0, 256);
        const collisionState = new DoomMapDynamicState(collisionMap);
        const collision = new DoomMapCollision(collisionMap, collisionState);
        const player = new DoomPlayerMotion(collision, 32, 512, 0);
        walk(player, 10, new WalkCommand(RUN, 0, 0));

        // Action
        walk(player, 70, new WalkCommand(0, 0, 0));

        // Assert
        expectEq(0, player.getBody().getMomentumX());
        expectEq(0, player.getBody().getMomentumY());
        expectEq(41 * FRACUNIT, player.getViewZ());
    });

    it("TurnsWithTheCommands", () => {
        // Arrange
        const collisionMap = hall(0, 256);
        const collisionState = new DoomMapDynamicState(collisionMap);
        const collision = new DoomMapCollision(collisionMap, collisionState);
        const player = new DoomPlayerMotion(collision, 256, 512, 0);

        // Action: 1280 per tic is 7.03 degrees, and 64 tics a quarter of a turn
        walk(player, 64, new WalkCommand(0, 0, 1280));

        // Assert
        expectEq(ANG90 >>> 0, player.getBody().getAngle());
        expectEq(256 * FRACUNIT, player.getBody().getX());
    });

    it("AWallStopsThePlayerAtItsRadius", () => {
        // Arrange
        const collisionMap = hall(0, 256);
        const collisionState = new DoomMapDynamicState(collisionMap);
        const collision = new DoomMapCollision(collisionMap, collisionState);
        const player = new DoomPlayerMotion(collision, 256, 512, 180);

        // Action
        walk(player, 105, new WalkCommand(RUN, 0, 0));

        // Assert
        expectGe(player.getBody().getX(), 16 * FRACUNIT);
        expectLt(player.getBody().getX(), 18 * FRACUNIT);
        expectTrue(
            collision.checkPosition(player.getBody().getX(), player.getBody().getY(), DoomPlayerMotion.RADIUS).isFree(),
        );
    });

    it("SlidesAlongAWallThatItRunsInto", () => {
        // Arrange: north west, towards the west wall
        const collisionMap = hall(0, 256);
        const collisionState = new DoomMapDynamicState(collisionMap);
        const collision = new DoomMapCollision(collisionMap, collisionState);
        const player = new DoomPlayerMotion(collision, 128, 256, 135);

        // Action
        walk(player, 35, new WalkCommand(RUN, 0, 0));

        // Assert: stopped by the wall, it went on to the north
        expectLt(player.getBody().getX(), 18 * FRACUNIT);
        expectGe(player.getBody().getX(), 16 * FRACUNIT);
        expectGt(player.getBody().getY(), 450 * FRACUNIT);
    });

    it("ClimbsAStepOf24UnitsWithASmoothRiseOfTheView", () => {
        // Arrange
        const collisionMap = hall(24, 256);
        const collisionState = new DoomMapDynamicState(collisionMap);
        const collision = new DoomMapCollision(collisionMap, collisionState);
        const player = new DoomPlayerMotion(collision, 448, 512, 0);
        let lowestViewHeight = DoomPlayerMotion.VIEW_HEIGHT;
        let climbedAt = -1;

        // Action
        for (let tic = 0; tic < 40; tic++) {
            player.tic(new WalkCommand(WALK, 0, 0));
            if (climbedAt < 0 && player.getBody().getZ() === 24 * FRACUNIT) {
                climbedAt = tic;
            }
            if (player.getViewHeight() < lowestViewHeight) {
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
    });

    it("AHigherStepOrALowOpeningStopsThePlayer", () => {
        // Arrange
        const stepMap = hall(25, 256);
        const stepState = new DoomMapDynamicState(stepMap);
        const step = new DoomMapCollision(stepMap, stepState);
        const openingMap = hall(0, 55);
        const openingState = new DoomMapDynamicState(openingMap);
        const opening = new DoomMapCollision(openingMap, openingState);
        const climber = new DoomPlayerMotion(step, 448, 512, 0);
        const crawler = new DoomPlayerMotion(opening, 448, 512, 0);

        // Action
        walk(climber, 35, new WalkCommand(RUN, 0, 0));
        walk(crawler, 35, new WalkCommand(RUN, 0, 0));

        // Assert: they stop before the box of the body crosses the line x = 512
        expectLe(climber.getBody().getX() + DoomPlayerMotion.RADIUS, 512 * FRACUNIT);
        expectGt(climber.getBody().getX() + DoomPlayerMotion.RADIUS, 510 * FRACUNIT);
        expectLe(crawler.getBody().getX() + DoomPlayerMotion.RADIUS, 512 * FRACUNIT);
        expectEq(0, climber.getBody().getZ());
    });

    it("FallsDownWithGravityAndSquatsOnAHardLanding", () => {
        // Arrange: from the east room, 64 units over the west one
        const collisionMap = hall(64, 256);
        const collisionState = new DoomMapDynamicState(collisionMap);
        const collision = new DoomMapCollision(collisionMap, collisionState);
        const player = new DoomPlayerMotion(collision, 560, 512, 180);
        let ticsInTheAir = 0;
        let lowestViewHeight = DoomPlayerMotion.VIEW_HEIGHT;

        // Action
        for (let tic = 0; tic < 70; tic++) {
            player.tic(new WalkCommand(tic < 10 ? RUN : 0, 0, 0));
            if (player.getBody().getZ() > player.getBody().getFloorZ()) {
                ticsInTheAir++;
            }
            if (player.getViewHeight() < lowestViewHeight) {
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
    });

    it("TheViewBobsWhileThePlayerWalks", () => {
        // Arrange
        const collisionMap = hall(0, 256);
        const collisionState = new DoomMapDynamicState(collisionMap);
        const collision = new DoomMapCollision(collisionMap, collisionState);
        const player = new DoomPlayerMotion(collision, 32, 512, 0);
        let lowest = 1000 * FRACUNIT;
        let highest = -1000 * FRACUNIT;

        // Action
        for (let tic = 0; tic < 40; tic++) {
            player.tic(new WalkCommand(RUN, 0, 0));
            if (tic >= 10) {
                lowest = player.getViewZ() < lowest ? player.getViewZ() : lowest;
                highest = player.getViewZ() > highest ? player.getViewZ() : highest;
            }
        }

        // Assert: running, the bob is at its top, 16 units, and the eyes go 8
        // units up and down
        expectEq(DoomPlayerMotion.MAXIMUM_BOB, player.getBob());
        expectNear(49.0, units(highest), 0.1);
        expectNear(33.0, units(lowest), 0.1);
    });

    /**
    The player of the first map of a WAD file of the tests runs, steps aside and turns for a minute from its start, and
    never goes through a one sided wall nor under the floor; through the two sided walls or stopped by them
    */
    const expectThePlayerNeverGoesThroughAWall = (
        context: TestContext,
        fileName: string,
        throughTwoSidedWalls: boolean,
    ): void => {
        // Arrange
        const path = DoomTestWads.pathOf(fileName);
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound(fileName));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const marker = DoomMapPersistence.findMaps(directory).get(0);
        const map = DoomMapPersistence.importMap(input, directory, marker, new DoomSkyBackground("F_SKY1", "SKY1"));
        const things = DoomMapPersistence.importMapThings(input, directory, marker);
        input.close();
        const state = new DoomMapDynamicState(map);
        const collision = new DoomMapCollision(map, state, throughTwoSidedWalls);
        const startX = [0];
        const startY = [0];
        const startAngle = [0];
        DoomPlayerMotion.startOf(map, things, startX, startY, startAngle);
        const player = new DoomPlayerMotion(collision, startX[0]!, startY[0]!, startAngle[0]!);
        let moves = 0;
        let crossedWalls = 0;
        let belowTheFloor = 0;

        // Action: runs, steps aside and turns for a minute
        for (let tic = 0; tic < 35 * 60; tic++) {
            const x = player.getBody().getX();
            const y = player.getBody().getY();
            player.tic(
                new WalkCommand(
                    RUN,
                    Math.trunc(tic / 50) % 3 === 0 ? 0x28 : 0,
                    Math.trunc(tic / 35) % 4 === 0 ? 300 : 0,
                ),
            );
            const move = new DoomDirectedLine(
                x,
                y,
                (player.getBody().getX() - x) | 0,
                (player.getBody().getY() - y) | 0,
            );
            moves += move.getDirectionX() !== 0 || move.getDirectionY() !== 0 ? 1 : 0;
            for (let i = 0; i < collision.getWallCount(); i++) {
                const wall = collision.getWall(i);
                const line = wall.getLine();
                if (
                    wall.getBackSector() !== DoomWall.NO_SECTOR ||
                    (move.getDirectionX() === 0 && move.getDirectionY() === 0)
                ) {
                    continue;
                }
                const from = DoomPlanarGeometry.pointOnDivlineSide(x, y, line);
                const to = DoomPlanarGeometry.pointOnDivlineSide(
                    (x + move.getDirectionX()) | 0,
                    (y + move.getDirectionY()) | 0,
                    line,
                );
                const start = DoomPlanarGeometry.pointOnDivlineSide(line.getX(), line.getY(), move);
                const end = DoomPlanarGeometry.pointOnDivlineSide(
                    (line.getX() + line.getDirectionX()) | 0,
                    (line.getY() + line.getDirectionY()) | 0,
                    move,
                );
                crossedWalls += from !== to && start !== end ? 1 : 0;
            }
            belowTheFloor += player.getBody().getZ() < player.getBody().getFloorZ() ? 1 : 0;
        }

        // Assert
        expectEq(0, crossedWalls);
        expectEq(0, belowTheFloor);
        expectGt(moves, 35 * 10);
    };

    it("ThePlayerOfE1M1OfTheDoomWadNeverGoesThroughAWall", (context: TestContext) => {
        expectThePlayerNeverGoesThroughAWall(context, "doom.wad", false);
    });

    it("ThePlayerOfE1M1OfTheSharewareWadNeverGoesThroughAWall", (context: TestContext) => {
        expectThePlayerNeverGoesThroughAWall(context, "doomShareware.wad", false);
    });

    it("ThroughTheTwoSidedWallsThePlayerOfE1M1NeverGoesThroughAOneSidedWall", (context: TestContext) => {
        expectThePlayerNeverGoesThroughAWall(context, "doom.wad", true);
    });
});
