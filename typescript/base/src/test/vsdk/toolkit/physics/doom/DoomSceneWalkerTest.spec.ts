// Translation of cpp/base/src/test/vsdk/toolkit/physics/doom/DoomSceneWalkerTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectGt, expectLe, expectNear } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspLeaf } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeaf.js";
import { DoomBspLineSegment } from "vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineFlag } from "vsdk/toolkit/environment/geometry/doom/DoomLineFlag.js";
import { DoomLineSideIndex } from "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.js";
import { DoomLineBlockGrid } from "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.js";
import { DoomLineSide } from "vsdk/toolkit/environment/geometry/doom/DoomLineSide.js";
import { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomMapDynamicState } from "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.js";
import { DoomMapThing } from "vsdk/toolkit/environment/geometry/doom/DoomMapThing.js";
import { DoomMapThingType } from "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.js";
import { DoomSector } from "vsdk/toolkit/environment/geometry/doom/DoomSector.js";
import { DoomSectorReachRejectionTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.js";
import { DoomSkyBackground } from "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.js";
import { SceneWalker } from "vsdk/toolkit/environment/scene/SceneWalker.js";
import { WalkCommand } from "vsdk/toolkit/environment/scene/WalkCommand.js";
import { FixedPointDefs } from "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.js";
import { DoomMapCollision } from "vsdk/toolkit/physics/doom/DoomMapCollision.js";
import { DoomPlayerMotion } from "vsdk/toolkit/physics/doom/DoomPlayerMotion.js";
import { DoomSceneWalker } from "vsdk/toolkit/physics/doom/DoomSceneWalker.js";

/**
The tests of DoomSceneWalker, with their helpers. The C++ `ASSERT_*` inside
the loop are the `expect*` here, which stop the test as they do.
*/
describe("DoomSceneWalkerTest", () => {
    const FRACUNIT = FixedPointDefs.FRACUNIT;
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

    /**
    The first player at a point, facing an angle in degrees
    */
    const playerAt = (x: number, y: number, angle: number): ArrayList<DoomMapThing> => {
        const things = new ArrayList<DoomMapThing>();
        things.add(new DoomMapThing(new Vector2Di(x, y), angle, DoomMapThingType.PLAYER_1_START.getDoomEdNum(), 7));
        return things;
    };

    it("StartsAtTheStartOfTheFirstPlayerWithItsEyes", () => {
        // Arrange
        const map = hall(16, 256);

        // Action
        const west = new DoomSceneWalker(map, playerAt(256, 512, 90));
        const middle = new DoomSceneWalker(map, new ArrayList<DoomMapThing>());

        // Assert: without a start, the middle of the map facing east
        expectDoubleEq(256.0, west.getEyePosition().x());
        expectDoubleEq(512.0, west.getEyePosition().y());
        expectDoubleEq(41.0, west.getEyePosition().z());
        expectNear(Math.acos(-1.0) / 2.0, west.getYaw(), 1e-9);
        expectDoubleEq(512.0, middle.getEyePosition().x());
        expectDoubleEq(512.0, middle.getEyePosition().y());
        expectDoubleEq(0.0, middle.getYaw());
        expectEq(SceneWalker.WALKING, west.getStatus());
        expectEq(35, west.getTicsPerSecond());
    });

    it("WalksAsThePlayerOfTheEngineAndNeverStops", () => {
        // Arrange: the motion of a player on the same map, at the same start
        const map = hall(16, 256);
        const state = new DoomMapDynamicState(map);
        const collision = new DoomMapCollision(map, state, true);
        const motion = new DoomPlayerMotion(collision, 256, 512, 0);
        const walker = new DoomSceneWalker(map, playerAt(256, 512, 0));
        for (let i = 0; i < 140; i++) {
            // Action: run, step aside and turn, up the step into the east room and against its wall
            const command = new WalkCommand(i < 100 ? RUN : 0, i % 3 === 0 ? 0x18 : 0, i >= 20 && i < 30 ? 640 : 0);
            motion.tic(command);
            walker.tic(command);

            // Assert
            const eye = walker.getEyePosition();
            expectDoubleEq(motion.getBody().getX() / 65536.0, eye.x(), "tic " + i);
            expectDoubleEq(motion.getBody().getY() / 65536.0, eye.y(), "tic " + i);
            expectDoubleEq(motion.getViewZ() / 65536.0, eye.z(), "tic " + i);
            expectEq(SceneWalker.WALKING, walker.getStatus(), "tic " + i);
        }
        expectGt(walker.getEyePosition().x(), 512.0);
    });

    it("GoesThroughTheWallsWithASectorBehindAndNotThroughTheOthers", () => {
        // Arrange: east rooms closed as a door (the ceiling on the floor) and with a step of 64 units
        const closed = new DoomSceneWalker(hall(0, 0), playerAt(256, 512, 0));
        const step = new DoomSceneWalker(hall(64, 256), playerAt(256, 512, 0));

        // Action: run east for three seconds, against the east wall
        for (let i = 0; i < 105; i++) {
            closed.tic(new WalkCommand(RUN, 0, 0));
            step.tic(new WalkCommand(RUN, 0, 0));
        }
        // Action: stand until the momentum and the bob of the walk end
        for (let i = 0; i < 70; i++) {
            closed.tic(new WalkCommand());
            step.tic(new WalkCommand());
        }

        // Assert: in the east rooms, on their floors, stopped by the one sided east wall (the radius is 16 units)
        expectGt(closed.getEyePosition().x(), 900.0);
        expectLe(closed.getEyePosition().x(), 1024.0 - 16.0);
        expectEq(0, closed.getMotion().getBody().getZ());
        expectGt(step.getEyePosition().x(), 900.0);
        expectLe(step.getEyePosition().x(), 1024.0 - 16.0);
        expectEq(64 * FRACUNIT, step.getMotion().getBody().getZ());
        expectDoubleEq(64.0 + 41.0, step.getEyePosition().z());
    });
});
