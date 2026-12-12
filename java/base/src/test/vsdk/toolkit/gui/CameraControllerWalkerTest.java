package vsdk.toolkit.gui;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.scene.SceneWalker;
import vsdk.toolkit.environment.scene.WalkCommand;
import vsdk.toolkit.environment.scene.WalkCommandSource;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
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
        event.keycode = keycode;
        event.modifierMask = modifierMask;
        return event;
    }

    /**
    The time at which the tics given are due, half a tic later
    */
    static double after(int tics)
    {
        return START + (tics + 0.5) / 35.0;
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
}
