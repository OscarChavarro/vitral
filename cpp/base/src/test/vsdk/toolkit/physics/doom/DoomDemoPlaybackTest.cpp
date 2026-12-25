#include <gtest/gtest.h>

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
namespace {

DoomDemo createDemo()
{
    java::ArrayList<DoomTicCommand> commands;
    for ( int tic = 1; tic <= 2; tic++ ) {
        commands.add(DoomTicCommand(-tic, 0, 0, 0));
        commands.add(DoomTicCommand(tic, 0, 0, 0));
    }
    const bool playing[DoomDemo::MAXIMUM_PLAYERS] = {true, true, false, false};
    return DoomDemo(109, 3, 1, 1, 0, false, false, false, 1, playing, commands);
}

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
    ASSERT_NE(nullptr, first);
    ASSERT_NE(nullptr, second);
    EXPECT_EQ(1, first->getForwardMove());
    EXPECT_EQ(2, second->getForwardMove());
    EXPECT_EQ(nullptr, none);
    EXPECT_EQ(2, playback.getTic());
    EXPECT_TRUE(playback.isFinished());
}

TEST(DoomDemoPlaybackTest, given_demoWithOptions_when_read_then_eachOptionIsTheOneGiven)
{
    // Arrange
    const bool playing[DoomDemo::MAXIMUM_PLAYERS] = {true, false, false, true};
    const DoomDemo demo(110, 4, 2, 7, 1, true, false, true, 3, playing, java::ArrayList<DoomTicCommand>());
    const DoomDemo fastDemo(110, 4, 2, 7, 0, false, true, false, 0, playing, java::ArrayList<DoomTicCommand>());

    // Action
    const DoomDemoPlayback playback(&demo);

    // Assert
    EXPECT_EQ(&demo, playback.getDemo());
    EXPECT_EQ(110, demo.getVersion());
    EXPECT_EQ(4, demo.getSkill());
    EXPECT_EQ(2, demo.getEpisode());
    EXPECT_EQ(7, demo.getMap());
    EXPECT_EQ(1, demo.getDeathmatch());
    EXPECT_TRUE(demo.isRespawn());
    EXPECT_FALSE(demo.isFast());
    EXPECT_TRUE(demo.isNoMonsters());
    EXPECT_FALSE(fastDemo.isRespawn());
    EXPECT_TRUE(fastDemo.isFast());
    EXPECT_FALSE(fastDemo.isNoMonsters());
    EXPECT_EQ(3, demo.getConsolePlayer());
    EXPECT_EQ(2, demo.getPlayerCount());
    EXPECT_FALSE(demo.isPlaying(1));
    EXPECT_TRUE(demo.isPlaying(3));
    EXPECT_EQ(0, demo.getTicCount());
}
