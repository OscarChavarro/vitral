#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/WalkCommand.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomDemoPlayback.h"
#include "vsdk/toolkit/physics/doom/DoomTicCommand.h"

/*
C++ counterpart of Java's `DoomDemoPlaybackTest`: the playback of a demo of
two players (1 and 2) with the view of the player 2, 2 tics: the commands of
the player 2 move forward 1 and 2.
*/

static DoomDemo createDemo()
{
    static const BOOLEAN playing[DoomDemo::MAXIMUM_PLAYERS] = { TRUE, TRUE, FALSE, FALSE };
    ArrayList<DoomTicCommand> commands;
    long tic;

    for ( tic = 1; tic <= 2; tic++ ) {
        commands.add(DoomTicCommand(-tic, 0, 0, 0));
        commands.add(DoomTicCommand(tic, 0, 0, 0));
    }
    return DoomDemo(109, 3, 1, 1, 0, FALSE, FALSE, FALSE, 1, playing, commands);
}

TEST(DoomDemoPlaybackTest, given_demo_when_played_then_commandsOfThePlayerOfTheViewThenNone)
{
    // Arrange
    const DoomDemo demo = createDemo();
    DoomDemoPlayback playback(&demo);

    // Action
    const WalkCommand* first = playback.nextCommand();
    const WalkCommand* second = playback.nextCommand();
    const WalkCommand* none = playback.nextCommand();

    // Assert
    ASSERT_TRUE(first != NULL);
    ASSERT_TRUE(second != NULL);
    EXPECT_EQ(first->getForwardMove(), 1);
    EXPECT_EQ(second->getForwardMove(), 2);
    EXPECT_TRUE(none == NULL);
    EXPECT_EQ(playback.getTic(), 2);
    EXPECT_TRUE(playback.isFinished());
}

VITRAL_TEST_MAIN()
