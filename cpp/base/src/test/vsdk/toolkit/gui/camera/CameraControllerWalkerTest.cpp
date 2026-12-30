#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/scene/SceneWalker.h"
#include "vsdk/toolkit/environment/scene/WalkCommandSource.h"
#include "vsdk/toolkit/gui/camera/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/camera/CameraControllerWalker.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"

/**
The tests of CameraControllerWalker, with one who walks that keeps the commands of its tics.
*/
class CameraControllerWalkerTest : public ::testing::Test
{
  protected:
    /**
    One who walks at 35 tics per second that does not move: its eyes are at (1, 2, 3), looking along +y
    */
    class RecordingWalker : public SceneWalker
    {
      private:
        int status;
        java::ArrayList<WalkCommand> commands;

      public:
        RecordingWalker();
        void setStatus(int inStatus);
        const java::ArrayList<WalkCommand> &getCommands() const;
        int getTicsPerSecond() const override;
        int getStatus() const override;
        void tic(const WalkCommand &command) override;
        Vector3Dd getEyePosition() const override;
        double getYaw() const override;
    };

    // The time of the first tick
    static constexpr double START = 10.0;

    Camera camera;
    RecordingWalker walker;

    /**
    A source of the commands given, one for each tic, and then none
    */
    class ListSource : public WalkCommandSource
    {
      private:
        const java::ArrayList<WalkCommand> &commands;
        int next;

      public:
        explicit ListSource(const java::ArrayList<WalkCommand> &inCommands);
        const WalkCommand *nextCommand() override;
    };

    /**
    The event of a key, with the modifiers given
    */
    static KeyEvent key(int keycode, int modifierMask);

    /**
    The time at which the tics given are due, half a tic later
    */
    static double after(int tics);

    static MouseEvent mouseAt(int x, int y);

    static MouseEvent wheelAt(int x, int y, int clicks);
};

constexpr double CameraControllerWalkerTest::START;

CameraControllerWalkerTest::RecordingWalker::RecordingWalker()
    : status(WALKING), commands()
{
}

void CameraControllerWalkerTest::RecordingWalker::setStatus(int inStatus)
{
    status = inStatus;
}

const java::ArrayList<WalkCommand> &CameraControllerWalkerTest::RecordingWalker::getCommands() const
{
    return commands;
}

int CameraControllerWalkerTest::RecordingWalker::getTicsPerSecond() const
{
    return 35;
}

int CameraControllerWalkerTest::RecordingWalker::getStatus() const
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
    return std::acos(-1.0) / 2.0;
}

CameraControllerWalkerTest::ListSource::ListSource(const java::ArrayList<WalkCommand> &inCommands)
    : commands(inCommands), next(0)
{
}

const WalkCommand *CameraControllerWalkerTest::ListSource::nextCommand()
{
    return next < commands.size() ? &commands.get(next++) : nullptr;
}

KeyEvent CameraControllerWalkerTest::key(int keycode, int modifierMask)
{
    KeyEvent event;
    event.setKeycode(keycode);
    event.setModifierMask(modifierMask);
    return event;
}

double CameraControllerWalkerTest::after(int tics)
{
    return START + (tics + 0.5) / 35.0;
}

MouseEvent CameraControllerWalkerTest::mouseAt(int x, int y)
{
    MouseEvent event;
    event.setX(x);
    event.setY(y);
    event.setButton(MouseEvent::BUTTON1);
    return event;
}

MouseEvent CameraControllerWalkerTest::wheelAt(int x, int y, int clicks)
{
    MouseEvent event = mouseAt(x, y);
    event.setClicks(clicks);
    return event;
}

TEST_F(CameraControllerWalkerTest, AKeyHeldWalksInEachTicDueAndTheCameraLooksFromTheEyes)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);

    // Action
    const bool taken = controller.processKeyPressedEvent(key(KeyEvent::KEY_W, 0));
    controller.tick(after(3));

    // Assert
    EXPECT_TRUE(taken);
    ASSERT_EQ(3, walker.getCommands().size());
    for (int i = 0; i < 3; i++)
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
    const bool space = controller.processKeyPressedEvent(key(KeyEvent::KEY_SPACE, KeyEvent::MASK_SHIFT));
    controller.processKeyReleasedEvent(key(KeyEvent::KEY_SPACE, KeyEvent::MASK_SHIFT));
    const bool control = controller.processKeyPressedEvent(key(KeyEvent::KEY_LCTRL, KeyEvent::MASK_SHIFT));
    const bool three = controller.processKeyPressedEvent(key(KeyEvent::KEY_3, 0));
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
    const bool taken = controller.processKeyPressedEvent(key(KeyEvent::KEY_UP, 0));
    controller.tick(after(5));

    // Assert: the keys are the ones of the flight, and the walker does not move the camera
    EXPECT_TRUE(taken);
    EXPECT_EQ(0, walker.getCommands().size());
    EXPECT_DOUBLE_EQ(start.x(), camera.getPosition().x());
    EXPECT_DOUBLE_EQ(start.y(), camera.getPosition().y());
    EXPECT_DOUBLE_EQ(start.z(), camera.getPosition().z());
}

TEST_F(CameraControllerWalkerTest, WithACommandSourceTheTicsTakeItsCommandsUntilItHasNoMore)
{
    // Arrange: a source of 3 commands, and the key W held
    java::ArrayList<WalkCommand> commands;
    for (int i = 0; i < 3; i++)
    {
        commands.add(WalkCommand(i, -i, 256 * i));
    }
    ListSource source(commands);
    CameraControllerWalker controller(&camera, &walker);
    controller.setCommandSource(&source);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_W, 0));
    controller.tick(START);

    // Action
    controller.tick(after(5));

    // Assert: C++ port note: the walker keeps copies, compared field by field where Java compares the references
    ASSERT_EQ(3, walker.getCommands().size());
    for (int i = 0; i < 3; i++)
    {
        EXPECT_EQ(commands.get(i).getForwardMove(), walker.getCommands().get(i).getForwardMove());
        EXPECT_EQ(commands.get(i).getSideMove(), walker.getCommands().get(i).getSideMove());
        EXPECT_EQ(commands.get(i).getTurn(), walker.getCommands().get(i).getTurn());
    }
}

TEST_F(CameraControllerWalkerTest, TheKeysStepBackwardAndToTheSides)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);

    // Action: backward and to the right, then to the left, and then nothing
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_s, 0)));
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_PERIOD, 0)));
    controller.tick(after(1));
    EXPECT_TRUE(controller.processKeyReleasedEvent(key(KeyEvent::KEY_s, 0)));
    EXPECT_TRUE(controller.processKeyReleasedEvent(key(KeyEvent::KEY_PERIOD, 0)));
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_a, 0)));
    controller.tick(after(2));
    EXPECT_TRUE(controller.processKeyReleasedEvent(key(KeyEvent::KEY_a, 0)));
    controller.tick(after(3));

    // Assert
    ASSERT_EQ(3, walker.getCommands().size());
    EXPECT_EQ(-0x19, walker.getCommands().get(0).getForwardMove());
    EXPECT_EQ(0x18, walker.getCommands().get(0).getSideMove());
    EXPECT_EQ(0, walker.getCommands().get(1).getForwardMove());
    EXPECT_EQ(-0x18, walker.getCommands().get(1).getSideMove());
    EXPECT_EQ(0, walker.getCommands().get(2).getSideMove());
}

TEST_F(CameraControllerWalkerTest, TheArrowsStepSidewaysWithAlt)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);

    // Action: to the right turning and stepping, and then to the left
    controller.processKeyPressedEvent(key(KeyEvent::KEY_RIGHT, 0));
    controller.tick(after(1));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_RIGHT, KeyEvent::MASK_ALT));
    controller.tick(after(2));
    controller.processKeyReleasedEvent(key(KeyEvent::KEY_RIGHT, KeyEvent::MASK_ALT));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_LEFT, KeyEvent::MASK_ALT));
    controller.tick(after(3));

    // Assert
    ASSERT_EQ(3, walker.getCommands().size());
    EXPECT_EQ(-320, walker.getCommands().get(0).getTurn());
    EXPECT_EQ(0, walker.getCommands().get(0).getSideMove());
    EXPECT_EQ(0, walker.getCommands().get(1).getTurn());
    EXPECT_EQ(0x18, walker.getCommands().get(1).getSideMove());
    EXPECT_EQ(0, walker.getCommands().get(2).getTurn());
    EXPECT_EQ(-0x18, walker.getCommands().get(2).getSideMove());
}

TEST_F(CameraControllerWalkerTest, CapsLockRunsUntilItIsPressedAgain)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_UP, 0));

    // Action
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_CAPSLOCK, 0)));
    EXPECT_TRUE(controller.processKeyReleasedEvent(key(KeyEvent::KEY_CAPSLOCK, 0)));
    controller.tick(after(1));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_CAPSLOCK, 0));
    controller.tick(after(2));

    // Assert
    ASSERT_EQ(2, walker.getCommands().size());
    EXPECT_EQ(0x32, walker.getCommands().get(0).getForwardMove());
    EXPECT_EQ(0x19, walker.getCommands().get(1).getForwardMove());
}

TEST_F(CameraControllerWalkerTest, DraggingTheMouseTurnsAndWalksInOneTic)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    controller.tick(START);

    // Action: to the right and up, nothing, a long way up and a long way down
    EXPECT_TRUE(controller.processMousePressedEvent(mouseAt(100, 100)));
    EXPECT_TRUE(controller.processMouseDraggedEvent(mouseAt(110, 80)));
    controller.tick(after(1));
    controller.tick(after(2));
    controller.processMouseDraggedEvent(mouseAt(110, -200));
    controller.tick(after(3));
    controller.processMouseDraggedEvent(mouseAt(110, 200));
    controller.tick(after(4));
    EXPECT_TRUE(controller.processMouseReleasedEvent(mouseAt(110, 200)));

    // A move without a button only sets where the next drag starts
    EXPECT_FALSE(controller.processMouseMovedEvent(mouseAt(300, 300)));
    controller.processMouseDraggedEvent(mouseAt(299, 300));
    controller.tick(after(5));

    // Assert
    ASSERT_EQ(5, walker.getCommands().size());
    EXPECT_EQ(-10 * CameraControllerWalker::MOUSE_TURN, walker.getCommands().get(0).getTurn());
    EXPECT_EQ(20, walker.getCommands().get(0).getForwardMove());
    EXPECT_EQ(0, walker.getCommands().get(1).getTurn());
    EXPECT_EQ(0, walker.getCommands().get(1).getForwardMove());
    EXPECT_EQ(WalkCommand::MAXIMUM_MOVE + 0, walker.getCommands().get(2).getForwardMove());
    EXPECT_EQ(-WalkCommand::MAXIMUM_MOVE, walker.getCommands().get(3).getForwardMove());
    EXPECT_EQ(CameraControllerWalker::MOUSE_TURN + 0, walker.getCommands().get(4).getTurn());
    EXPECT_EQ(0, walker.getCommands().get(4).getForwardMove());

    // The clicks and the wheel are left to the host
    EXPECT_FALSE(controller.processMouseClickedEvent(mouseAt(300, 300)));
    EXPECT_FALSE(controller.processMouseWheelEvent(wheelAt(300, 300, 1)));
}

TEST_F(CameraControllerWalkerTest, WithoutGroundTheEventsAreTheOnesOfTheFlight)
{
    // Arrange: another camera with the controller that flies alone
    walker.setStatus(SceneWalker::NO_GROUND);
    CameraControllerWalker controller(&camera, &walker);
    Camera other;
    CameraControllerAquynza flight(&other);

    // Action / Assert: each event has the answer of the flight
    controller.setDeltaMovement(3.0);
    flight.setDeltaMovement(3.0);
    EXPECT_EQ(flight.processKeyPressedEvent(key(KeyEvent::KEY_x, 0)),
              controller.processKeyPressedEvent(key(KeyEvent::KEY_x, 0)));
    EXPECT_EQ(flight.processKeyReleasedEvent(key(KeyEvent::KEY_x, 0)),
              controller.processKeyReleasedEvent(key(KeyEvent::KEY_x, 0)));
    EXPECT_EQ(flight.processMousePressedEvent(mouseAt(100, 100)),
              controller.processMousePressedEvent(mouseAt(100, 100)));
    EXPECT_EQ(flight.processMouseDraggedEvent(mouseAt(104, 97)),
              controller.processMouseDraggedEvent(mouseAt(104, 97)));
    EXPECT_EQ(flight.processMouseReleasedEvent(mouseAt(104, 97)),
              controller.processMouseReleasedEvent(mouseAt(104, 97)));
    EXPECT_EQ(flight.processMouseClickedEvent(mouseAt(104, 97)),
              controller.processMouseClickedEvent(mouseAt(104, 97)));
    EXPECT_EQ(flight.processMouseMovedEvent(mouseAt(104, 97)), controller.processMouseMovedEvent(mouseAt(104, 97)));
    EXPECT_EQ(flight.processMouseWheelEvent(wheelAt(104, 97, 1)),
              controller.processMouseWheelEvent(wheelAt(104, 97, 1)));

    // The camera flew as the other one, and nobody walked
    EXPECT_EQ(0, walker.getCommands().size());
    EXPECT_TRUE(camera.getPosition().subtract(Camera().getPosition()).length() > 1.0);
    EXPECT_NEAR(0.0, camera.getPosition().subtract(other.getPosition()).length(), 1.0e-12);
    EXPECT_NEAR(0.0, camera.getFront().subtract(other.getFront()).length(), 1.0e-12);
    EXPECT_DOUBLE_EQ(other.getFov(), camera.getFov());
}

TEST_F(CameraControllerWalkerTest, AnotherCameraLooksFromTheEyes)
{
    // Arrange
    CameraControllerWalker controller(&camera, &walker);
    Camera other;

    // Action
    controller.setCamera(&other);

    // Assert
    EXPECT_TRUE(controller.getCamera() == &other);
    EXPECT_DOUBLE_EQ(1.0, other.getPosition().x());
    EXPECT_DOUBLE_EQ(2.0, other.getPosition().y());
    EXPECT_DOUBLE_EQ(3.0, other.getPosition().z());
}
