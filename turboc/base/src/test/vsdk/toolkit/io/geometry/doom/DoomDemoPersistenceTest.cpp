#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomTicCommand.h"

/*
C++ counterpart of Java's `DoomDemoPersistenceTest`: the demos of the Doom
engine: headers of Doom 1.9 (13 bytes), of the long tics (version 111) and
of the demos before Doom 1.4 (7 bytes), each tic with the commands of the
players in the game, and the end marker.
*/
static const int MARKER = DoomDemoPersistence::END_MARKER;

/**
The demo of the bytes, or NULL; C++ port note: the problem (the IOException
of Java) goes to outProblem
*/
static DoomDemo* read(const int* values, int count, String* outProblem)
{
    ArrayList<unsigned char> bytes;
    int i;

    for ( i = 0; i < count; i++ ) {
        bytes.add((unsigned char)values[i]);
    }
    FilePersistenceElement* in = FilePersistenceElement::ofBytes(&bytes.get(0), (int)bytes.size());
    DoomDemo* demo = DoomDemoPersistence::importDemo(*in, (long)bytes.size(), outProblem);
    delete in;
    return demo;
}

TEST(DoomDemoPersistenceTest, given_demoOfDoom19_when_read_then_itsHeaderAndCommands)
{
    // Arrange: E1M5 at skill 3, the player 1 alone, 2 tics: running forward turning left, and use
    static const int bytes[] = {
        109, 3, 1, 5, 0, 0, 0, 0, 0, 1, 0, 0, 0,
        0x32, 0xF8, 0x05, 0x01,
        0, 0, 0, DoomTicCommand::USE,
        MARKER
    };
    String problem;

    // Action
    DoomDemo* demo = read(bytes, sizeof(bytes) / sizeof(bytes[0]), &problem);

    // Assert
    ASSERT_TRUE(demo != NULL);
    EXPECT_EQ(demo->getVersion(), 109);
    EXPECT_EQ(demo->getSkill(), 3);
    EXPECT_STREQ(demo->getMapName(TRUE).c_str(), "E1M5");
    EXPECT_STREQ(demo->getMapName(FALSE).c_str(), "MAP05");
    EXPECT_EQ(demo->getConsolePlayer(), 0);
    EXPECT_TRUE(demo->isPlaying(0));
    EXPECT_FALSE(demo->isPlaying(1));
    EXPECT_EQ(demo->getPlayerCount(), 1);
    EXPECT_EQ(demo->getTicCount(), 2);
    const DoomTicCommand& first = demo->getCommand(0, 0);
    EXPECT_EQ(first.getForwardMove(), 0x32);
    EXPECT_EQ(first.getSideMove(), -8);
    EXPECT_EQ(first.getTurn(), 0x0500);
    EXPECT_TRUE(first.isAttacking());
    EXPECT_TRUE(demo->getCommand(1, 0).isUsing());
    delete demo;
}

TEST(DoomDemoPersistenceTest, given_twoPlayersAndLongTics_when_read_then_commandsOfEachPlayerInEachTic)
{
    // Arrange: the players 1 and 3, the view of the player 3, turns of 16 bits
    static const int bytes[] = {
        DoomDemo::LONG_TICS_VERSION, 2, 1, 1, 1, 0, 0, 0, 2, 1, 0, 1, 0,
        0x19, 0, 0x34, 0x12, 0,
        0xE7, 0, 0xCC, 0xFF, 0,
        MARKER
    };
    String problem;

    // Action
    DoomDemo* demo = read(bytes, sizeof(bytes) / sizeof(bytes[0]), &problem);

    // Assert
    ASSERT_TRUE(demo != NULL);
    EXPECT_EQ(demo->getPlayerCount(), 2);
    EXPECT_EQ(demo->getTicCount(), 1);
    EXPECT_EQ(demo->getDeathmatch(), 1);
    EXPECT_EQ(demo->getPlayerIndex(2), 1);
    EXPECT_EQ(demo->getCommand(0, 0).getTurn(), 0x1234);
    EXPECT_EQ(demo->getCommand(0, 1).getForwardMove(), -0x19);
    EXPECT_EQ(demo->getCommand(0, 1).getTurn(), -0x34);
    delete demo;
}

TEST(DoomDemoPersistenceTest, given_demoBeforeDoom14_when_read_then_noVersionNorOptions)
{
    // Arrange
    static const int bytes[] = { 2, 1, 3, 1, 0, 0, 0, 0x19, 0, 0, 0, MARKER };
    String problem;

    // Action
    DoomDemo* demo = read(bytes, sizeof(bytes) / sizeof(bytes[0]), &problem);

    // Assert
    ASSERT_TRUE(demo != NULL);
    EXPECT_EQ(demo->getVersion(), DoomDemo::NO_VERSION);
    EXPECT_EQ(demo->getSkill(), 2);
    EXPECT_STREQ(demo->getMapName(TRUE).c_str(), "E1M3");
    EXPECT_EQ(demo->getTicCount(), 1);
    delete demo;
}

TEST(DoomDemoPersistenceTest, given_bytesAfterTheEndMarker_when_read_then_theDemoEndsAtTheMarker)
{
    // Arrange: 1 tic, the marker and 4 more bytes
    static const int bytes[] = {
        109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0,
        0x19, 0, 0, 0, MARKER, 1, 2, 3, 4
    };
    String problem;

    // Action
    DoomDemo* demo = read(bytes, sizeof(bytes) / sizeof(bytes[0]), &problem);

    // Assert
    ASSERT_TRUE(demo != NULL);
    EXPECT_EQ(demo->getTicCount(), 1);
    delete demo;
}

TEST(DoomDemoPersistenceTest, given_otherEngineOrNoMarkerOrNobody_when_read_then_nullOrFails)
{
    // Arrange
    static const int otherEngine[] = { 202, 3, 1, 1, MARKER };
    static const int noMarker[] = { 109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0x19, 0, 0, 0, 0x19 };
    static const int nobody[] = { 109, 3, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, MARKER };
    String otherEngineProblem;
    String noMarkerProblem;
    String nobodyProblem;

    // Action and assert: C++ port note: a failure is NULL with its problem (the IOException of Java)
    EXPECT_TRUE(read(otherEngine, sizeof(otherEngine) / sizeof(otherEngine[0]), &otherEngineProblem) == NULL);
    EXPECT_TRUE(otherEngineProblem.isEmpty());
    EXPECT_TRUE(read(noMarker, sizeof(noMarker) / sizeof(noMarker[0]), &noMarkerProblem) == NULL);
    EXPECT_FALSE(noMarkerProblem.isEmpty());
    EXPECT_TRUE(read(nobody, sizeof(nobody) / sizeof(nobody[0]), &nobodyProblem) == NULL);
    EXPECT_FALSE(nobodyProblem.isEmpty());
}

VITRAL_TEST_MAIN()
