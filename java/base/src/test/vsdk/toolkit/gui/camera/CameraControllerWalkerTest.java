package vsdk.toolkit.gui.camera;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.scene.SceneWalker;
import vsdk.toolkit.environment.scene.WalkCommand;
import vsdk.toolkit.environment.scene.WalkCommandSource;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of CameraControllerWalker, with one who walks that keeps the commands of its tics.
*/
class CameraControllerWalkerTest
{
    /**
    One who walks at 35 tics per second that does not move: its eyes are at (1, 2, 3), looking along +y
    */
    static class RecordingWalker extends SceneWalker
    {
        private int status;
        private final ArrayList<WalkCommand> commands;

        RecordingWalker()
        {
            status = WALKING;
            commands = new ArrayList<WalkCommand>();
        }

        void setStatus(int inStatus)
        {
            status = inStatus;
        }

        ArrayList<WalkCommand> getCommands()
        {
            return commands;
        }

        @Override
        public int getTicsPerSecond()
        {
            return 35;
        }

        @Override
        public int getStatus()
        {
            return status;
        }

        @Override
        public void tic(WalkCommand command)
        {
            commands.add(command);
        }

        @Override
        public Vector3Dd getEyePosition()
        {
            return new Vector3Dd(1, 2, 3);
        }

        @Override
        public double getYaw()
        {
            return Math.acos(-1.0) / 2.0;
        }
    }

    // The time of the first tick
    private static final double START = 10.0;

    private final Camera camera = new Camera();
    private final RecordingWalker walker = new RecordingWalker();

    /**
    The event of a key, with the modifiers given
    */
    static KeyEvent key(int keycode, int modifierMask)
    {
        KeyEvent event = new KeyEvent();
        event.setKeycode(keycode);
        event.setModifierMask(modifierMask);
        return event;
    }

    /**
    The time at which the tics given are due, half a tic later
    */
    static double after(int tics)
    {
        return START + (tics + 0.5) / 35.0;
    }

    private static MouseEvent mouseAt(int x, int y)
    {
        MouseEvent event = new MouseEvent();
        event.setX(x);
        event.setY(y);
        event.setButton(MouseEvent.BUTTON1);
        return event;
    }

    private static MouseEvent wheelAt(int x, int y, int clicks)
    {
        MouseEvent event = mouseAt(x, y);
        event.setClicks(clicks);
        return event;
    }

    @Test
    void aKeyHeldWalksInEachTicDueAndTheCameraLooksFromTheEyes()
    {
        // Arrange
        CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action
        final boolean taken = controller.processKeyPressedEvent(key(KeyEvent.KEY_W, 0));
        controller.tick(after(3));

        // Assert
        expectTrue(taken);
        expectEq(3, walker.getCommands().size());
        for ( int i = 0; i < 3; i++ ) {
            expectEq(0x19, walker.getCommands().get(i).getForwardMove());
            expectEq(0, walker.getCommands().get(i).getTurn());
        }
        expectDoubleEq(1.0, camera.getPosition().x());
        expectDoubleEq(2.0, camera.getPosition().y());
        expectDoubleEq(3.0, camera.getPosition().z());
    }

    @Test
    void shiftRunsAndTheKeysThatAreNotOfTheWalkAreLeftToTheHost()
    {
        // Arrange
        CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action: a running walk, and the keys of a game (use, attack, a weapon) pressed and released
        controller.processKeyPressedEvent(key(KeyEvent.KEY_W, KeyEvent.MASK_SHIFT));
        final boolean space = controller.processKeyPressedEvent(key(KeyEvent.KEY_SPACE, KeyEvent.MASK_SHIFT));
        controller.processKeyReleasedEvent(key(KeyEvent.KEY_SPACE, KeyEvent.MASK_SHIFT));
        final boolean control = controller.processKeyPressedEvent(key(KeyEvent.KEY_LCTRL, KeyEvent.MASK_SHIFT));
        final boolean three = controller.processKeyPressedEvent(key(KeyEvent.KEY_3, 0));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_LSHIFT, KeyEvent.MASK_SHIFT));
        controller.tick(after(2));

        // Assert
        expectFalse(space);
        expectFalse(control);
        expectFalse(three);
        expectEq(2, walker.getCommands().size());
        expectEq(0x32, walker.getCommands().get(0).getForwardMove());
        expectEq(0x32, walker.getCommands().get(1).getForwardMove());
    }

    @Test
    void aTurnStartsSlow()
    {
        // Arrange
        CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT, 0));
        controller.tick(after(CameraControllerWalker.SLOW_TURN_TICS + 1));

        // Assert: the count of the tics held goes up before the test, so the first SLOW_TURN_TICS - 1 tics go slow
        expectEq(CameraControllerWalker.SLOW_TURN_TICS + 1, walker.getCommands().size());
        expectEq(320, walker.getCommands().get(0).getTurn());
        expectEq(320, walker.getCommands().get(CameraControllerWalker.SLOW_TURN_TICS - 2).getTurn());
        expectEq(640, walker.getCommands().get(CameraControllerWalker.SLOW_TURN_TICS - 1).getTurn());
    }

    @Test
    void aPauseRunsTenTicsAtMost()
    {
        // Arrange
        CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action
        controller.tick(START + 5.0);

        // Assert
        expectEq(CameraControllerWalker.MAXIMUM_TICS_PER_TICK, walker.getCommands().size());
    }

    @Test
    void noTicsRunOnceTheWalkerStops()
    {
        // Arrange
        CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);
        walker.setStatus(SceneWalker.STOPPED);

        // Action
        controller.tick(after(5));

        // Assert
        expectEq(0, walker.getCommands().size());
    }

    @Test
    void withoutGroundTheCameraFlies()
    {
        // Arrange
        walker.setStatus(SceneWalker.NO_GROUND);
        final Vector3Dd start = camera.getPosition();
        CameraControllerWalker controller = new CameraControllerWalker(camera, walker);

        // Action
        controller.tick(START);
        final boolean taken = controller.processKeyPressedEvent(key(KeyEvent.KEY_UP, 0));
        controller.tick(after(5));

        // Assert: the keys are the ones of the flight, and the walker does not move the camera
        expectTrue(taken);
        expectEq(0, walker.getCommands().size());
        expectDoubleEq(start.x(), camera.getPosition().x());
        expectDoubleEq(start.y(), camera.getPosition().y());
        expectDoubleEq(start.z(), camera.getPosition().z());
    }

    /**
    A source of the commands given, one for each tic, and then none
    */
    static class ListSource implements WalkCommandSource
    {
        private final ArrayList<WalkCommand> commands;
        private int next;

        ListSource(ArrayList<WalkCommand> inCommands)
        {
            commands = inCommands;
            next = 0;
        }

        @Override
        public WalkCommand nextCommand()
        {
            return next < commands.size() ? commands.get(next++) : null;
        }
    }

    @Test
    void withACommandSourceTheTicsTakeItsCommandsUntilItHasNoMore()
    {
        // Arrange: a source of 3 commands, and the key W held
        ArrayList<WalkCommand> commands = new ArrayList<WalkCommand>();
        for ( int i = 0; i < 3; i++ ) {
            commands.add(new WalkCommand(i, -i, 256 * i));
        }
        CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.setCommandSource(new ListSource(commands));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_W, 0));
        controller.tick(START);

        // Action
        controller.tick(after(5));

        // Assert
        expectEq(3, walker.getCommands().size());
        for ( int i = 0; i < 3; i++ ) {
            expectTrue(walker.getCommands().get(i) == commands.get(i));
        }
    }

    @Test
    void theKeysStepBackwardAndToTheSides()
    {
        // Arrange
        final CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action: backward and to the right, then to the left, and then nothing
        expectTrue(controller.processKeyPressedEvent(key(KeyEvent.KEY_s, 0)));
        expectTrue(controller.processKeyPressedEvent(key(KeyEvent.KEY_PERIOD, 0)));
        controller.tick(after(1));
        expectTrue(controller.processKeyReleasedEvent(key(KeyEvent.KEY_s, 0)));
        expectTrue(controller.processKeyReleasedEvent(key(KeyEvent.KEY_PERIOD, 0)));
        expectTrue(controller.processKeyPressedEvent(key(KeyEvent.KEY_a, 0)));
        controller.tick(after(2));
        expectTrue(controller.processKeyReleasedEvent(key(KeyEvent.KEY_a, 0)));
        controller.tick(after(3));

        // Assert
        expectEq(3, walker.getCommands().size());
        expectEq(-0x19, walker.getCommands().get(0).getForwardMove());
        expectEq(0x18, walker.getCommands().get(0).getSideMove());
        expectEq(0, walker.getCommands().get(1).getForwardMove());
        expectEq(-0x18, walker.getCommands().get(1).getSideMove());
        expectEq(0, walker.getCommands().get(2).getSideMove());
    }

    @Test
    void theArrowsStepSidewaysWithAlt()
    {
        // Arrange
        final CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action: to the right turning and stepping, and then to the left
        controller.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT, 0));
        controller.tick(after(1));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT, KeyEvent.MASK_ALT));
        controller.tick(after(2));
        controller.processKeyReleasedEvent(key(KeyEvent.KEY_RIGHT, KeyEvent.MASK_ALT));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT, KeyEvent.MASK_ALT));
        controller.tick(after(3));

        // Assert
        expectEq(3, walker.getCommands().size());
        expectEq(-320, walker.getCommands().get(0).getTurn());
        expectEq(0, walker.getCommands().get(0).getSideMove());
        expectEq(0, walker.getCommands().get(1).getTurn());
        expectEq(0x18, walker.getCommands().get(1).getSideMove());
        expectEq(0, walker.getCommands().get(2).getTurn());
        expectEq(-0x18, walker.getCommands().get(2).getSideMove());
    }

    @Test
    void capsLockRunsUntilItIsPressedAgain()
    {
        // Arrange
        final CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_UP, 0));

        // Action
        expectTrue(controller.processKeyPressedEvent(key(KeyEvent.KEY_CAPSLOCK, 0)));
        expectTrue(controller.processKeyReleasedEvent(key(KeyEvent.KEY_CAPSLOCK, 0)));
        controller.tick(after(1));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_CAPSLOCK, 0));
        controller.tick(after(2));

        // Assert
        expectEq(2, walker.getCommands().size());
        expectEq(0x32, walker.getCommands().get(0).getForwardMove());
        expectEq(0x19, walker.getCommands().get(1).getForwardMove());
    }

    @Test
    void draggingTheMouseTurnsAndWalksInOneTic()
    {
        // Arrange
        final CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action: to the right and up, nothing, a long way up and a long way down
        expectTrue(controller.processMousePressedEvent(mouseAt(100, 100)));
        expectTrue(controller.processMouseDraggedEvent(mouseAt(110, 80)));
        controller.tick(after(1));
        controller.tick(after(2));
        controller.processMouseDraggedEvent(mouseAt(110, -200));
        controller.tick(after(3));
        controller.processMouseDraggedEvent(mouseAt(110, 200));
        controller.tick(after(4));
        expectTrue(controller.processMouseReleasedEvent(mouseAt(110, 200)));

        // A move without a button only sets where the next drag starts
        expectFalse(controller.processMouseMovedEvent(mouseAt(300, 300)));
        controller.processMouseDraggedEvent(mouseAt(299, 300));
        controller.tick(after(5));

        // Assert
        expectEq(5, walker.getCommands().size());
        expectEq(-10 * CameraControllerWalker.MOUSE_TURN, walker.getCommands().get(0).getTurn());
        expectEq(20, walker.getCommands().get(0).getForwardMove());
        expectEq(0, walker.getCommands().get(1).getTurn());
        expectEq(0, walker.getCommands().get(1).getForwardMove());
        expectEq(WalkCommand.MAXIMUM_MOVE, walker.getCommands().get(2).getForwardMove());
        expectEq(-WalkCommand.MAXIMUM_MOVE, walker.getCommands().get(3).getForwardMove());
        expectEq(CameraControllerWalker.MOUSE_TURN, walker.getCommands().get(4).getTurn());
        expectEq(0, walker.getCommands().get(4).getForwardMove());

        // The clicks and the wheel are left to the host
        expectFalse(controller.processMouseClickedEvent(mouseAt(300, 300)));
        expectFalse(controller.processMouseWheelEvent(wheelAt(300, 300, 1)));
    }

    @Test
    void withoutGroundTheEventsAreTheOnesOfTheFlight()
    {
        // Arrange: another camera with the controller that flies alone
        walker.setStatus(SceneWalker.NO_GROUND);
        final CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        final Camera other = new Camera();
        final CameraControllerAquynza flight = new CameraControllerAquynza(other);

        // Action / Assert: each event has the answer of the flight
        controller.setDeltaMovement(3.0);
        flight.setDeltaMovement(3.0);
        expectEq(flight.processKeyPressedEvent(key(KeyEvent.KEY_x, 0)),
                  controller.processKeyPressedEvent(key(KeyEvent.KEY_x, 0)));
        expectEq(flight.processKeyReleasedEvent(key(KeyEvent.KEY_x, 0)),
                  controller.processKeyReleasedEvent(key(KeyEvent.KEY_x, 0)));
        expectEq(flight.processMousePressedEvent(mouseAt(100, 100)),
                  controller.processMousePressedEvent(mouseAt(100, 100)));
        expectEq(flight.processMouseDraggedEvent(mouseAt(104, 97)),
                  controller.processMouseDraggedEvent(mouseAt(104, 97)));
        expectEq(flight.processMouseReleasedEvent(mouseAt(104, 97)),
                  controller.processMouseReleasedEvent(mouseAt(104, 97)));
        expectEq(flight.processMouseClickedEvent(mouseAt(104, 97)),
                  controller.processMouseClickedEvent(mouseAt(104, 97)));
        expectEq(flight.processMouseMovedEvent(mouseAt(104, 97)), controller.processMouseMovedEvent(mouseAt(104, 97)));
        expectEq(flight.processMouseWheelEvent(wheelAt(104, 97, 1)),
                  controller.processMouseWheelEvent(wheelAt(104, 97, 1)));

        // The camera flew as the other one, and nobody walked
        expectEq(0, walker.getCommands().size());
        expectTrue(camera.getPosition().subtract(new Camera().getPosition()).length() > 1.0);
        expectNear(0.0, camera.getPosition().subtract(other.getPosition()).length(), 1.0e-12);
        expectNear(0.0, camera.getFront().subtract(other.getFront()).length(), 1.0e-12);
        expectDoubleEq(other.getFov(), camera.getFov());
    }

    @Test
    void anotherCameraLooksFromTheEyes()
    {
        // Arrange
        final CameraControllerWalker controller = new CameraControllerWalker(camera, walker);
        final Camera other = new Camera();

        // Action
        controller.setCamera(other);

        // Assert
        expectTrue(controller.getCamera() == other);
        expectDoubleEq(1.0, other.getPosition().x());
        expectDoubleEq(2.0, other.getPosition().y());
        expectDoubleEq(3.0, other.getPosition().z());
    }
}
