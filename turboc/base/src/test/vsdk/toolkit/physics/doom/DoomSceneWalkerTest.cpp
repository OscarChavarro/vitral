#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"
#include "vsdk/toolkit/environment/scene/WalkCommand.h"
#include "vsdk/toolkit/physics/doom/DoomMapCollision.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/physics/doom/DoomSceneWalker.h"

/**
The tests of DoomSceneWalker, with their helpers.
*/
class DoomSceneWalkerTest
{
  protected:
    enum { WALK = 0x19 };
    enum { RUN = 0x32 };

    /**
    The block map of a map, with blocks of 128 units from the origin (0, 0):
    each block lists, after the line 0 as the engine writes it, the lines
    whose box touches the block
    */
    static DoomLineBlockGrid blockMapOf(const ArrayList<Vector2Di> &vertices,
                                        const ArrayList<DoomLine> &lines, long columns, long rows);

    /**
    A hall of 1024 x 1024 units split by the two sided line x = 512: the west
    room (sector 0) has its floor at 0 and its ceiling at 256, the east room
    (sector 1) its floor and its ceiling at the heights given
    */
    static DoomMap hall(long eastFloor, long eastCeiling);

    /**
    The first player at a point, facing an angle in degrees
    */
    static ArrayList<DoomMapThing> playerAt(long x, long y, long angle);
};


DoomLineBlockGrid DoomSceneWalkerTest::blockMapOf(const ArrayList<Vector2Di> &vertices,
                                                   const ArrayList<DoomLine> &lines,
                                                   long columns, long rows)
{
    ArrayList<short> words;
    words.add(0);
    words.add(0);
    words.add(((short)(columns)));
    words.add(((short)(rows)));
    for (long i = 0; i < columns * rows; i++)
    {
        words.add(0);
    }
    for (long row = 0; row < rows; row++)
    {
        for (long column = 0; column < columns; column++)
        {
            words.set(DoomLineBlockGrid::HEADER_WORDS + row * columns + column, ((short)(words.size())));
            words.add(0);
            for (long i = 0; i < lines.size(); i++)
            {
                const Vector2Di &a = vertices.get(lines.get(i).getStartVertex());
                const Vector2Di &b = vertices.get(lines.get(i).getEndVertex());
                const long left = a.x() < b.x() ? a.x() : b.x();
                const long right = a.x() < b.x() ? b.x() : a.x();
                const long bottom = a.y() < b.y() ? a.y() : b.y();
                const long top = a.y() < b.y() ? b.y() : a.y();
                if (right >= column * 128 && left <= column * 128 + 128 && top >= row * 128 &&
                    bottom <= row * 128 + 128)
                {
                    words.add(((short)(i)));
                }
            }
            words.add(DoomLineBlockGrid::LIST_END);
        }
    }
    return DoomLineBlockGrid(words);
}

DoomMap DoomSceneWalkerTest::hall(long eastFloor, long eastCeiling)
{
    ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(512, 0));
    vertices.add(Vector2Di(1024, 0));
    vertices.add(Vector2Di(1024, 1024));
    vertices.add(Vector2Di(512, 1024));
    vertices.add(Vector2Di(0, 1024));
    ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 256, String("FLOOR"), String("CEIL"), 160, 0, 0));
    sectors.add(DoomSector(eastFloor, eastCeiling, String("FLOOR"), String("CEIL"), 160, 0, 0));
    ArrayList<DoomLineSide> sides;
    for (long sector = 0; sector < 2; sector++)
    {
        sides.add(DoomLineSide(Vector2Di(0, 0), String("-"), String("-"), String("WALL"), sector));
    }
    // The walls look inside, at their right
    ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 0, DoomLineFlag::BLOCKS, 0, 0, 0, DoomLineSideIndex::NO_SIDE));
    lines.add(DoomLine(2, 1, DoomLineFlag::BLOCKS, 0, 0, 1, DoomLineSideIndex::NO_SIDE));
    lines.add(DoomLine(3, 2, DoomLineFlag::BLOCKS, 0, 0, 1, DoomLineSideIndex::NO_SIDE));
    lines.add(DoomLine(4, 3, DoomLineFlag::BLOCKS, 0, 0, 1, DoomLineSideIndex::NO_SIDE));
    lines.add(DoomLine(5, 4, DoomLineFlag::BLOCKS, 0, 0, 0, DoomLineSideIndex::NO_SIDE));
    lines.add(DoomLine(0, 5, DoomLineFlag::BLOCKS, 0, 0, 0, DoomLineSideIndex::NO_SIDE));
    lines.add(DoomLine(1, 4, DoomLineFlag::TWO_SIDED, 0, 0, 1, 0));
    ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(1, 4, 0x4000, 6, 0, 0));
    segs.add(DoomBspLineSegment(4, 1, -0x4000, 6, 1, 0));
    ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(1, 0));
    subSectors.add(DoomBspLeaf(1, 1));
    ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(512, 0), Vector2Di(0, 1024), Bounds2Di(Vector2Di(512, 0), Vector2Di(1024, 1024)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(512, 1024)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    ArrayList<unsigned char> rejectBytes;
    return DoomMap(String("HALL"), DoomSkyBackground(String("F_SKY1"), String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, blockMapOf(vertices, lines, 9, 9),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}

ArrayList<DoomMapThing> DoomSceneWalkerTest::playerAt(long x, long y, long angle)
{
    ArrayList<DoomMapThing> things;
    things.add(DoomMapThing(Vector2Di(x, y), angle,
                           DoomMapThingType(DoomMapThingType::PLAYER_1_START).getDoomEdNum(), 7));
    return things;
}

TEST_F(DoomSceneWalkerTest, StartsAtTheStartOfTheFirstPlayerWithItsEyes)
{
    // Arrange
    const DoomMap map = hall(16, 256);

    // Action
    const DoomSceneWalker west(map, playerAt(256, 512, 90));
    const DoomSceneWalker middle(map, ArrayList<DoomMapThing>());

    // Assert: without a start, the middle of the map facing east
    EXPECT_DOUBLE_EQ(256.0, west.getEyePosition().x());
    EXPECT_DOUBLE_EQ(512.0, west.getEyePosition().y());
    EXPECT_DOUBLE_EQ(41.0, west.getEyePosition().z());
    EXPECT_NEAR(acos(-1.0) / 2.0, west.getYaw(), 1e-9);
    EXPECT_DOUBLE_EQ(512.0, middle.getEyePosition().x());
    EXPECT_DOUBLE_EQ(512.0, middle.getEyePosition().y());
    EXPECT_DOUBLE_EQ(0.0, middle.getYaw());
    EXPECT_EQ(SceneWalker::WALKING, west.getStatus());
    EXPECT_EQ(35, west.getTicsPerSecond());
}

TEST_F(DoomSceneWalkerTest, WalksAsThePlayerOfTheEngineAndNeverStops)
{
    // Arrange: the motion of a player on the same map, at the same start
    const DoomMap map = hall(16, 256);
    const DoomMapDynamicState state(map);
    const DoomMapCollision collision(map, state, TRUE);
    DoomPlayerMotion motion(collision, 256, 512, 0);
    DoomSceneWalker walker(map, playerAt(256, 512, 0));

    for (long i = 0; i < 140; i++)
    {
        // Action: run, step aside and turn, up the step into the east room and against its wall
        const WalkCommand command(i < 100 ? RUN : 0, i % 3 == 0 ? 0x18 : 0, i >= 20 && i < 30 ? 640 : 0);
        motion.tic(command);
        walker.tic(command);

        // Assert
        const Vector3Dd eye = walker.getEyePosition();
        if (!EXPECT_DOUBLE_EQ(motion.getBody().getX() / 65536.0, eye.x()))
        {
            printf("tic %ld\n", (long)(i));
            return;
        }
        if (!EXPECT_DOUBLE_EQ(motion.getBody().getY() / 65536.0, eye.y()))
        {
            printf("tic %ld\n", (long)(i));
            return;
        }
        if (!EXPECT_DOUBLE_EQ(motion.getViewZ() / 65536.0, eye.z()))
        {
            printf("tic %ld\n", (long)(i));
            return;
        }
        if (!EXPECT_EQ(SceneWalker::WALKING, walker.getStatus()))
        {
            printf("tic %ld\n", (long)(i));
            return;
        }
    }
    EXPECT_GT(walker.getEyePosition().x(), 512.0);
}

TEST_F(DoomSceneWalkerTest, GoesThroughTheWallsWithASectorBehindAndNotThroughTheOthers)
{
    long i;
    // Arrange: east rooms closed as a door (the ceiling on the floor) and with a step of 64 units
    DoomSceneWalker closed(hall(0, 0), playerAt(256, 512, 0));
    DoomSceneWalker step(hall(64, 256), playerAt(256, 512, 0));

    // Action: run east for three seconds, against the east wall
    for (i = 0; i < 105; i++)
    {
        closed.tic(WalkCommand(RUN, 0, 0));
        step.tic(WalkCommand(RUN, 0, 0));
    }

    // Action: stand until the momentum and the bob of the walk end
    for (i = 0; i < 70; i++)
    {
        closed.tic(WalkCommand());
        step.tic(WalkCommand());
    }

    // Assert: in the east rooms, on their floors, stopped by the one sided east wall (the radius is 16 units)
    EXPECT_GT(closed.getEyePosition().x(), 900.0);
    EXPECT_LE(closed.getEyePosition().x(), 1024.0 - 16.0);
    EXPECT_EQ(0, closed.getMotion().getBody().getZ());
    EXPECT_GT(step.getEyePosition().x(), 900.0);
    EXPECT_LE(step.getEyePosition().x(), 1024.0 - 16.0);
    EXPECT_EQ(64 * FixedPointDefs::FRACUNIT, step.getMotion().getBody().getZ());
    EXPECT_DOUBLE_EQ(64.0 + 41.0, step.getEyePosition().z());
}

VITRAL_TEST_MAIN()
