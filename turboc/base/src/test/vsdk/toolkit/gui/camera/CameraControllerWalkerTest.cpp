#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/scene/SceneWalker.h"
#include "vsdk/toolkit/environment/scene/WalkCommandSource.h"
#include "vsdk/toolkit/gui/camera/CameraControllerWalker.h"
#include "vsdk/toolkit/gui/KeyEvent.h"

/**
The tests of CameraControllerWalker, with one who walks that keeps the commands of its tics.
*/
class CameraControllerWalkerTest
{
  protected:
    /**
    One who walks at 35 tics per second that does not move: its eyes are at (1, 2, 3), looking along +y
    */
    class RecordingWalker : public SceneWalker
    {
      private:
        long status;
        ArrayList<WalkCommand> commands;

      public:
        RecordingWalker();
        void setStatus(long inStatus);
        const ArrayList<WalkCommand> &getCommands() const;
        long getTicsPerSecond() const;
        long getStatus() const;
        void tic(const WalkCommand &command);
        Vector3Dd getEyePosition() const;
        double getYaw() const;
    };

    // The time of the first tick
    static const double START;

    Camera camera;
    RecordingWalker walker;

    /**
    The event of a key, with the modifiers given
    */
    static KeyEvent key(long keycode, long modifierMask);

    /**
    The time at which the tics given are due, half a tic later
    */
    static double after(long tics);
};

const double CameraControllerWalkerTest::START = 10.0;


CameraControllerWalkerTest::RecordingWalker::RecordingWalker()
    : status(WALKING), commands()
{
}

void CameraControllerWalkerTest::RecordingWalker::setStatus(long inStatus)
{
    status = inStatus;
}

const ArrayList<WalkCommand> &CameraControllerWalkerTest::RecordingWalker::getCommands() const
{
    return commands;
}

long CameraControllerWalkerTest::RecordingWalker::getTicsPerSecond() const
{
    return 35;
}

long CameraControllerWalkerTest::RecordingWalker::getStatus() const
{
    return status;
}

void CameraControllerWalkerTest::RecordingWalker::tic(const WalkCommand &command)
{
    commands.add(command);
}

Vector3Dd CameraControllerWalkerTest::RecordingWalker::getEyePosition() const
{
    return Vector3Dd(1, 2, 3);
}

double CameraControllerWalkerTest::RecordingWalker::getYaw() const
{
    return acos(-1.0) / 2.0;
}

KeyEvent CameraControllerWalkerTest::key(long keycode, long modifierMask)
{
    KeyEvent event;
    event.setKeycode(keycode);
    event.setModifierMask(modifierMask);
    return event;
}

double CameraControllerWalkerTest::after(long tics)
{
    return START + (tics + 0.5) / 35.0;
}

TEST_F(CameraControllerWalkerTest, AKeyHeldWalksInEachTicDueAndTheCameraLooksFromTheEyes)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);

    // Action
    const BOOLEAN taken = controller.processKeyPressedEvent(key(KeyEvent::KEY_W, 0));
    controller.tick(after(3));

    // Assert
    EXPECT_TRUE(taken);
    ASSERT_EQ(3, walker.getCommands().size());
    for (long i = 0; i < 3; i++)
    {
        EXPECT_EQ(0x19, walker.getCommands().get(i).getForwardMove());
        EXPECT_EQ(0, walker.getCommands().get(i).getTurn());
    }
    EXPECT_DOUBLE_EQ(1.0, camera.getPosition().x());
    EXPECT_DOUBLE_EQ(2.0, camera.getPosition().y());
    EXPECT_DOUBLE_EQ(3.0, camera.getPosition().z());
}

TEST_F(CameraControllerWalkerTest, ShiftRunsAndTheKeysThatAreNotOfTheWalkAreLeftToTheHost)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);

    // Action: a running walk, and the keys of a game (use, attack, a weapon) pressed and released
    controller.processKeyPressedEvent(key(KeyEvent::KEY_W, KeyEvent::MASK_SHIFT));
    const BOOLEAN space = controller.processKeyPressedEvent(key(KeyEvent::KEY_SPACE, KeyEvent::MASK_SHIFT));
    controller.processKeyReleasedEvent(key(KeyEvent::KEY_SPACE, KeyEvent::MASK_SHIFT));
    const BOOLEAN control = controller.processKeyPressedEvent(key(KeyEvent::KEY_LCTRL, KeyEvent::MASK_SHIFT));
    const BOOLEAN three = controller.processKeyPressedEvent(key(KeyEvent::KEY_3, 0));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_LSHIFT, KeyEvent::MASK_SHIFT));
    controller.tick(after(2));

    // Assert
    EXPECT_FALSE(space);
    EXPECT_FALSE(control);
    EXPECT_FALSE(three);
    ASSERT_EQ(2, walker.getCommands().size());
    EXPECT_EQ(0x32, walker.getCommands().get(0).getForwardMove());
    EXPECT_EQ(0x32, walker.getCommands().get(1).getForwardMove());
}

TEST_F(CameraControllerWalkerTest, ATurnStartsSlow)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_LEFT, 0));
    controller.tick(after(CameraControllerWalker::SLOW_TURN_TICS + 1));

    // Assert: the count of the tics held goes up before the test, so the first SLOW_TURN_TICS - 1 tics go slow
    ASSERT_EQ(CameraControllerWalker::SLOW_TURN_TICS + 1, walker.getCommands().size());
    EXPECT_EQ(320, walker.getCommands().get(0).getTurn());
    EXPECT_EQ(320, walker.getCommands().get(CameraControllerWalker::SLOW_TURN_TICS - 2).getTurn());
    EXPECT_EQ(640, walker.getCommands().get(CameraControllerWalker::SLOW_TURN_TICS - 1).getTurn());
}

TEST_F(CameraControllerWalkerTest, APauseRunsTenTicsAtMost)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);

    // Action
    controller.tick(START + 5.0);

    // Assert
    EXPECT_EQ(CameraControllerWalker::MAXIMUM_TICS_PER_TICK, walker.getCommands().size());
}

TEST_F(CameraControllerWalkerTest, NoTicsRunOnceTheWalkerStops)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);
    walker.setStatus(SceneWalker::STOPPED);

    // Action
    controller.tick(after(5));

    // Assert
    EXPECT_EQ(0, walker.getCommands().size());
}

TEST_F(CameraControllerWalkerTest, WithoutGroundTheCameraFlies)
{
    // Arrange
    walker.setStatus(SceneWalker::NO_GROUND);
    const Vector3Dd start = camera.getPosition();
    CameraControllerWalker controller(&camera, &walker);

    // Action
    controller.tick(START);
    const BOOLEAN taken = controller.processKeyPressedEvent(key(KeyEvent::KEY_UP, 0));
    controller.tick(after(5));

    // Assert: the keys are the ones of the flight, and the walker does not move the camera
    EXPECT_TRUE(taken);
    EXPECT_EQ(0, walker.getCommands().size());
    EXPECT_DOUBLE_EQ(start.x(), camera.getPosition().x());
    EXPECT_DOUBLE_EQ(start.y(), camera.getPosition().y());
    EXPECT_DOUBLE_EQ(start.z(), camera.getPosition().z());
}

/**
A source of the commands given, one for each tic, and then none
*/
class ListSource : public WalkCommandSource
{
  private:
    const ArrayList<WalkCommand> *commands;
    long next;

  public:
    explicit ListSource(const ArrayList<WalkCommand> *inCommands)
        : commands(inCommands), next(0)
    {
    }

    virtual const WalkCommand *nextCommand()
    {
        if (next < commands->size())
        {
            return &commands->get(next++);
        }
        return NULL;
    }
};

TEST_F(CameraControllerWalkerTest, WithACommandSourceTheTicsTakeItsCommandsUntilItHasNoMore)
{
    // Arrange: a source of 3 commands, and the key W held
    ArrayList<WalkCommand> commands;
    long i;
    for (i = 0; i < 3; i++)
    {
        commands.add(WalkCommand(i, -i, 256 * i));
    }
    CameraControllerWalker controller(&camera, &walker);
    ListSource source(&commands);
    controller.setCommandSource(&source);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_W, 0));
    controller.tick(START);

    // Action
    controller.tick(after(5));

    // Assert: C++ port note: the walker keeps copies, so the commands are compared by their fields
    ASSERT_EQ(3, walker.getCommands().size());
    for (i = 0; i < 3; i++)
    {
        EXPECT_EQ(commands.get(i).getForwardMove(), walker.getCommands().get(i).getForwardMove());
        EXPECT_EQ(commands.get(i).getSideMove(), walker.getCommands().get(i).getSideMove());
        EXPECT_EQ(commands.get(i).getTurn(), walker.getCommands().get(i).getTurn());
    }
}

VITRAL_TEST_MAIN()
