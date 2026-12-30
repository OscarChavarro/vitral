package vsdk.toolkit.gui.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.gui.KeyEvent;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the keyboard control of a ray gizmo: its activation, the commands
of the numeric pad and the edition of its five numbers.
*/
class RayGizmoInteractionTechniquesTest
{
    private static final double EPS = 1.0e-9;

    private static KeyEvent key(int keycode)
    {
        KeyEvent event = new KeyEvent();

        event.setKeycode(keycode);
        return event;
    }

    private static KeyEvent typed(char character)
    {
        KeyEvent event = new KeyEvent();

        event.setUnicodeId(character);
        return event;
    }

    /// Gives the technique a ray that starts at (1, 2, 3) and points to +X
    private static void pointToX(RayGizmoInteractionTechniques technique)
    {
        Ray ray = new Ray(new Vector3Dd(1, 2, 3), new Vector3Dd(1, 0, 0));

        technique.setRay(ray);
    }

    /// Unit vector from its yaw and pitch, in degrees
    private static Vector3Dd direction(double yaw, double pitch)
    {
        double y = yaw * Math.PI / 180.0;
        double p = pitch * Math.PI / 180.0;

        return new Vector3Dd(Math.cos(p) * Math.cos(y), Math.cos(p) * Math.sin(y), Math.sin(p));
    }

    @Test
    void given_aVisibleGizmo_when_created_then_isActiveWithTheRayOfTheGizmo()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);

        // Action
        RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo);

        // Assert
        // (the gizmo points up; the pitch is limited to 89 degrees)
        assertThat(technique.isActive()).isTrue();
        assertThat(technique.getInputGizmo()).isEqualTo(gizmo.getInputGizmo());
        assertThat(technique.getInputGizmo().getValue(4)).isCloseTo(89.0, offset(EPS));
    }

    @Test
    void given_theActivationKeys_when_pressed_then_theGizmoIsToggled()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);
        RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo, KeyEvent.KEY_F5, KeyEvent.KEY_F6);

        // Action
        boolean first = technique.processKeyPressedEvent(key(KeyEvent.KEY_F5));
        boolean visibleAfterFirst = gizmo.isVisible();
        double secondsWhenInactive = gizmo.getDisableAfterElapsedSeconds();
        boolean ignored = technique.processKeyPressedEvent(key(KeyEvent.KEY_NUM6));
        boolean second = technique.processKeyPressedEvent(key(KeyEvent.KEY_F6));
        boolean visibleAfterSecond = gizmo.isVisible();
        double secondsWhenActive = gizmo.getDisableAfterElapsedSeconds();
        technique.processKeyPressedEvent(key(KeyEvent.KEY_NUM5));

        // Assert
        assertThat(first).isTrue();
        assertThat(visibleAfterFirst).isFalse();
        assertThat(secondsWhenInactive).isCloseTo(2.0, offset(EPS));
        // An inactive gizmo does not use the other keys
        assertThat(ignored).isFalse();
        assertThat(second).isTrue();
        assertThat(visibleAfterSecond).isTrue();
        // While it is active it never hides by itself
        assertThat(secondsWhenActive).isGreaterThan(1.0e300);
        assertThat(technique.isActive()).isFalse();
    }

    @Test
    void given_oneActivationKey_when_anotherIsPressed_then_nothingChanges()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);
        RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo, KeyEvent.KEY_F5);

        // Action
        boolean other = technique.processKeyPressedEvent(key(KeyEvent.KEY_F6));
        boolean activeAfterOther = technique.isActive();
        technique.processKeyPressedEvent(key(KeyEvent.KEY_F5));

        // Assert
        assertThat(other).isFalse();
        assertThat(activeAfterOther).isTrue();
        assertThat(technique.isActive()).isFalse();
    }

    @Test
    void given_theNumericPad_when_movementKeysArePressed_then_theOriginMovesATenth()
    {
        // 1. Arrange
        int[] keys = {
            KeyEvent.KEY_NUM4, KeyEvent.KEY_NUM6, KeyEvent.KEY_NUM2,
            KeyEvent.KEY_NUM8, KeyEvent.KEY_NUM1, KeyEvent.KEY_NUM7
        };
        Vector3Dd[] expected = {
            new Vector3Dd(0.9, 2, 3), new Vector3Dd(1.1, 2, 3), new Vector3Dd(1, 1.9, 3),
            new Vector3Dd(1, 2.1, 3), new Vector3Dd(1, 2, 2.9), new Vector3Dd(1, 2, 3.1)
        };

        for ( int i = 0; i < 6; i++ ) {
            RayGizmo gizmo = new RayGizmo(null, 0);
            RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo);
            pointToX(technique);

            // Action
            boolean processed = technique.processKeyPressedEvent(key(keys[i]));
            gizmo.acquireSnapshot();

            // Assert
            assertThat(processed).as("" + i).isTrue();
            assertThat(gizmo.getPosition().distance(expected[i])).as("" + i).isCloseTo(0.0, offset(EPS));
            assertThat(gizmo.getDirection().distance(new Vector3Dd(1, 0, 0))).as("" + i).isCloseTo(0.0, offset(EPS));
        }
    }

    @Test
    void given_theNumericPad_when_turningKeysArePressed_then_theDirectionTurnsFiveDegrees()
    {
        // 1. Arrange
        int[] keys = {
            KeyEvent.KEY_NUMASTERISK, KeyEvent.KEY_NUMSLASH,
            KeyEvent.KEY_NUMPLUS, KeyEvent.KEY_NUMMINUS
        };
        double[][] angles = {{-5, 0}, {5, 0}, {0, 5}, {0, -5}};

        for ( int i = 0; i < 4; i++ ) {
            RayGizmo gizmo = new RayGizmo(null, 0);
            RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo);
            pointToX(technique);

            // Action
            boolean processed = technique.processKeyPressedEvent(key(keys[i]));
            gizmo.acquireSnapshot();

            // Assert
            assertThat(processed).as("" + i).isTrue();
            assertThat(gizmo.getDirection().distance(direction(angles[i][0], angles[i][1]))).as("" + i).isCloseTo(0.0, offset(EPS));
            assertThat(gizmo.getPosition().distance(new Vector3Dd(1, 2, 3))).as("" + i).isCloseTo(0.0, offset(EPS));
        }
    }

    @Test
    void given_manyPitchSteps_when_applied_then_thePitchStopsBeforeTheVertical()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);
        RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo);

        pointToX(technique);

        // Action
        for ( int i = 0; i < 30; i++ ) {
            technique.processKeyPressedEvent(key(KeyEvent.KEY_NUMPLUS));
        }
        double highest = technique.getInputGizmo().getValue(4);
        for ( int i = 0; i < 60; i++ ) {
            technique.processKeyPressedEvent(key(KeyEvent.KEY_NUMMINUS));
        }
        double lowest = technique.getInputGizmo().getValue(4);

        // Assert
        assertThat(highest).isCloseTo(89.0, offset(EPS));
        assertThat(lowest).isCloseTo(-89.0, offset(EPS));
    }

    @Test
    void given_theNumericPad_when_reflectionKeysArePressed_then_theirMaximumChanges()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 1);
        RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo);

        // Action
        technique.processKeyPressedEvent(key(KeyEvent.KEY_NUM9));
        int afterMore = gizmo.getMaxNumOfReflections();
        for ( int i = 0; i < 4; i++ ) {
            technique.processKeyPressedEvent(key(KeyEvent.KEY_NUM3));
        }

        // Assert
        assertThat(afterMore).isEqualTo(2);
        assertThat(gizmo.getMaxNumOfReflections()).isEqualTo(0);
    }

    @Test
    void given_typedNumbers_when_enterIsPressed_then_theyAreApplied()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);
        RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo);

        pointToX(technique);
        gizmo.acquireSnapshot();

        // Action
        // x = 7, and a pitch of 95 degrees that is limited
        technique.processKeyPressedEvent(typed('7'));
        for ( int i = 0; i < 4; i++ ) {
            technique.processKeyPressedEvent(key(KeyEvent.KEY_TAB));
        }
        technique.processKeyPressedEvent(typed('9'));
        boolean digitProcessed = technique.processKeyPressedEvent(typed('5'));
        boolean pendingBeforeEnter = gizmo.acquireSnapshot() != null;
        boolean editingBeforeEnter = technique.getInputGizmo().isEditing();
        technique.processKeyPressedEvent(key(KeyEvent.KEY_ENTER));
        gizmo.acquireSnapshot();

        // Assert
        assertThat(digitProcessed).isTrue();
        assertThat(pendingBeforeEnter).isFalse();
        assertThat(editingBeforeEnter).isTrue();
        assertThat(technique.getInputGizmo().isEditing()).isFalse();
        assertThat(gizmo.getPosition().distance(new Vector3Dd(7, 2, 3))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getDirection().distance(direction(0, 89))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_aTypedNumber_when_theNumericPadIsUsed_then_theEditionIsDiscarded()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);
        RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo);

        pointToX(technique);

        // Action
        technique.processKeyPressedEvent(typed('7'));
        technique.processKeyPressedEvent(key(KeyEvent.KEY_NUM6));

        // Assert
        assertThat(technique.getInputGizmo().isEditing()).isFalse();
        assertThat(technique.getInputGizmo().getValue(0)).isCloseTo(1.1, offset(EPS));
    }

    @Test
    void given_anUnrelatedKeyOrNoRay_when_processed_then_nothingChanges()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);
        RayGizmoInteractionTechniques technique = new RayGizmoInteractionTechniques(gizmo);

        pointToX(technique);
        gizmo.acquireSnapshot();

        // Action
        boolean processed = technique.processKeyPressedEvent(typed('q'));
        technique.setRay(null);

        // Assert
        assertThat(processed).isFalse();
        assertThat(gizmo.acquireSnapshot()).isNull();
    }
}
