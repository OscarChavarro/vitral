package vsdk.toolkit.gui.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.offset;

/**
Complements the tests of each transformation gizmo: the plane handles of the
translation gizmo, the camera ring of the rotation gizmo, the letter keys of
the three of them, and their behaviour without a camera or with parameters
that are not valid.
*/
class TransformationGizmosCommandsTest
{
    private static final double EPS = 1.0e-9;

    /// Prepares a camera of 400 x 400 pixels at (5, -6, 4), looking at the origin
    private static void placeCamera(Camera camera)
    {
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 400);
        camera.setPosition(new Vector3Dd(5, -6, 4));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
    }

    private static KeyEvent key(int keycode, char character)
    {
        KeyEvent event = new KeyEvent();

        event.setKeycode(keycode);
        event.setUnicodeId(character);
        return event;
    }

    private static MouseEvent mouseOver(Camera camera, Vector3Dd point)
    {
        Vector3Dd pixel = camera.projectPointUsingRayMethod(point);
        MouseEvent event = new MouseEvent();

        event.setX((int)Math.round(pixel.x()));
        event.setY((int)Math.round(pixel.y()));
        return event;
    }

    @Test
    void given_letterKeys_when_translating_then_eachOneMovesATenthAlongItsAxis()
    {
        // 1. Arrange
        char[] keys = {'x', 'X', 'y', 'Y', 'z', 'Z'};
        Vector3Dd[] expected = {
            new Vector3Dd(-0.1, 0, 0), new Vector3Dd(0.1, 0, 0), new Vector3Dd(0, -0.1, 0),
            new Vector3Dd(0, 0.1, 0), new Vector3Dd(0, 0, -0.1), new Vector3Dd(0, 0, 0.1)
        };
        Camera camera = new Camera();

        placeCamera(camera);
        for ( int i = 0; i < 6; i++ ) {
            TranslateGizmo gizmo = new TranslateGizmo(camera);
            TranslateGizmoInteractionTechnique technique = new TranslateGizmoInteractionTechnique(gizmo);
            gizmo.setTransformationMatrix(new Matrix4x4d());

            // Action
            boolean changed = technique.processKeyPressedEvent(key(KeyEvent.KEY_NONE, keys[i]));

            // Assert
            assertThat(changed).as("" + i).isTrue();
            assertThat(gizmo.getPosition().distance(expected[i])).as("" + i).isCloseTo(0.0, offset(EPS));
            assertThat(gizmo.getTransformationMatrix().extractTranslation().distance(expected[i])).as("" + i).isCloseTo(0.0, offset(EPS));
        }
    }

    @Test
    void given_theHandleOfAPlane_when_dragged_then_theGizmoMovesOnlyInThatPlane()
    {
        // 1. Arrange
        int[] groups = {
            TranslateGizmo.XY_PLANE_GROUP, TranslateGizmo.YZ_PLANE_GROUP, TranslateGizmo.XZ_PLANE_GROUP
        };
        // Points over a segment of each handle, relative to the scale of the gizmo
        // (seen from the camera, they are not behind another handle)
        Vector3Dd[] handles = {
            new Vector3Dd(0.32, 0.16, 0), new Vector3Dd(0, 0.16, 0.32), new Vector3Dd(0.16, 0, 0.32)
        };
        Vector3Dd[] movements = {
            new Vector3Dd(0.5, 0.25, 0), new Vector3Dd(0, 0.5, 0.25), new Vector3Dd(0.5, 0, 0.25)
        };
        Camera camera = new Camera();

        placeCamera(camera);
        for ( int i = 0; i < 3; i++ ) {
            TranslateGizmo gizmo = new TranslateGizmo(camera);
            TranslateGizmoInteractionTechnique technique = new TranslateGizmoInteractionTechnique(gizmo);
            gizmo.setTransformationMatrix(new Matrix4x4d());
            Vector3Dd start = handles[i].multiply(gizmo.getCurrentScale());

            // Action
            technique.processMouseMovedEvent(mouseOver(camera, start));
            int selection = gizmo.getCurrentSelection();
            technique.processMousePressedEvent(mouseOver(camera, start));
            boolean dragged = technique.processMouseDraggedEvent(mouseOver(camera, start.add(movements[i])));

            // Assert
            assertThat(selection).as("" + i).isEqualTo(groups[i]);
            assertThat(dragged).as("" + i).isTrue();
            // (the coordinates of the pixels are rounded)
            assertThat(gizmo.getPosition().distance(movements[i])).as("" + i).isCloseTo(0.0, offset(0.08));
            // The coordinate perpendicular to the plane is exact
            assertThat(i == 0 ? gizmo.getPosition().z() : i == 1 ? gizmo.getPosition().x() : gizmo.getPosition().y()).as("" + i).isCloseTo(0.0, offset(EPS));
        }
    }

    @Test
    void given_aSelectedPlane_when_updated_then_onlyItsBoxIsShown()
    {
        // 1. Arrange
        int[] groups = {
            TranslateGizmo.XY_PLANE_GROUP, TranslateGizmo.YZ_PLANE_GROUP, TranslateGizmo.XZ_PLANE_GROUP
        };
        int[] segments = {
            TranslateGizmo.XYY_SEGMENT_ELEMENT, TranslateGizmo.YZZ_SEGMENT_ELEMENT, TranslateGizmo.XZZ_SEGMENT_ELEMENT
        };
        Camera camera = new Camera();

        placeCamera(camera);
        for ( int i = 0; i < 3; i++ ) {
            TranslateGizmo gizmo = new TranslateGizmo(camera);
            gizmo.setPersistentSelection(groups[i]);

            // Action
            gizmo.setTransformationMatrix(new Matrix4x4d());

            // Assert
            for ( int j = 0; j < 3; j++ ) {
                // (the numbers of the elements start at 1)
                SimpleBody box = gizmo.getElements().get(TranslateGizmo.XY_BOX_ELEMENT - 1 + j);
                assertThat(box.getGeometry() != null).as("" + i).isEqualTo(i == j);
                for ( int k = 0; k < 2; k++ ) {
                    ColorRgb color = gizmo.getElements().get(segments[j] - 1 + k).getMaterial().getDiffuse();
                    assertThat(color.distance(new ColorRgb(1, 1, 0)) < EPS).as("" + i).isEqualTo(i == j);
                }
            }
            // The box is centered in the square of the handle
            Vector3Dd center =
                gizmo.getElements().get(TranslateGizmo.XY_BOX_ELEMENT - 1 + i).getPosition().multiply(
                    1.0 / gizmo.getCurrentScale());
            Vector3Dd expected = new Vector3Dd(i == 1 ? 0 : 0.15, i == 2 ? 0 : 0.15, i == 0 ? 0 : 0.15);
            assertThat(center.distance(expected)).as("" + i).isCloseTo(0.0, offset(EPS));
        }
    }

    @Test
    void given_anOrthogonalCamera_when_buildingALineStrip_then_itFacesTheViewDirection()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.setOrthogonalZoom(0.25);
        TranslateGizmo gizmo = new TranslateGizmo(camera);
        gizmo.setTransformationMatrix(new Matrix4x4d());
        Vector3Dd front = camera.getFront().normalized();
        Vector3Dd left = camera.getLeft().normalized();
        TranslateGizmoLineSegment across = new TranslateGizmoLineSegment(new Vector3Dd(0, 0, 0), left, new ColorRgb(1, 0, 0));
        TranslateGizmoLineSegment toTheViewer = new TranslateGizmoLineSegment(new Vector3Dd(0, 0, 0), front, new ColorRgb(1, 0, 0));

        // Action
        Vector3Dd[] acrossStrip = gizmo.buildLineStrip(across);
        Vector3Dd[] viewerStrip = gizmo.buildLineStrip(toTheViewer);

        // Assert
        double width = gizmo.getLineWidthInWorldUnits();
        Vector3Dd acrossSide = acrossStrip[0].subtract(acrossStrip[1]);
        Vector3Dd viewerSide = viewerStrip[0].subtract(viewerStrip[1]);
        assertThat(acrossSide.length()).isCloseTo(width, offset(EPS));
        assertThat(acrossSide.dotProduct(front)).isCloseTo(0.0, offset(EPS));
        assertThat(acrossSide.dotProduct(left)).isCloseTo(0.0, offset(EPS));
        // A line that points to the viewer still has its width in the screen
        assertThat(viewerSide.length()).isCloseTo(width, offset(EPS));
        assertThat(viewerSide.dotProduct(front)).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_letterKeys_when_scaling_then_eachOneChangesItsFactor()
    {
        // 1. Arrange
        char[] keys = {'x', 'X', 'y', 'Y', 'z', 'Z'};
        Vector3Dd[] expected = {
            new Vector3Dd(1 / 1.1, 1, 1), new Vector3Dd(1.1, 1, 1), new Vector3Dd(1, 1 / 1.1, 1),
            new Vector3Dd(1, 1.1, 1), new Vector3Dd(1, 1, 1 / 1.1), new Vector3Dd(1, 1, 1.1)
        };
        Camera camera = new Camera();

        placeCamera(camera);
        for ( int i = 0; i < 6; i++ ) {
            ScaleGizmo gizmo = new ScaleGizmo(camera);
            ScaleGizmoInteractionTechnique technique = new ScaleGizmoInteractionTechnique(gizmo);

            // Action
            boolean changed = technique.processKeyPressedEvent(key(KeyEvent.KEY_NONE, keys[i]));

            // Assert
            assertThat(changed).as("" + i).isTrue();
            assertThat(gizmo.getScale().distance(expected[i])).as("" + i).isCloseTo(0.0, offset(EPS));
        }
    }

    @Test
    void given_controlAndArrows_when_scaling_then_downAndLeftShrinkEveryAxis()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        ScaleGizmo gizmo = new ScaleGizmo(camera);
        KeyEvent left = key(KeyEvent.KEY_LEFT, '\0');
        KeyEvent down = key(KeyEvent.KEY_DOWN, '\0');
        KeyEvent other = key(KeyEvent.KEY_F1, '\0');

        left.setModifierMask(KeyEvent.MASK_CTRL);
        down.setModifierMask(KeyEvent.MASK_CTRL);

        // Action
        boolean changed = gizmo.processKeyPressedEvent(left) && gizmo.processKeyPressedEvent(down);
        boolean otherChanged = gizmo.processKeyPressedEvent(other) ||
            gizmo.processKeyPressedEvent(key(KeyEvent.KEY_NONE, 'q'));

        // Assert
        assertThat(changed).isTrue();
        assertThat(otherChanged).isFalse();
        double factor = 1 / (1.1 * 1.1);
        assertThat(gizmo.getScale().distance(new Vector3Dd(factor, factor, factor))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_theScaleGizmoWithoutCamera_when_used_then_nothingIsSelected()
    {
        // 1. Arrange
        ScaleGizmo gizmo = new ScaleGizmo();
        ScaleGizmoInteractionTechnique technique = new ScaleGizmoInteractionTechnique(gizmo);
        MouseEvent event = new MouseEvent();

        // Action
        gizmo.setPosition(new Vector3Dd(1, 2, 3));
        technique.processMousePressedEvent(event);
        technique.processMouseMovedEvent(event);
        boolean dragged = technique.processMouseDraggedEvent(event);

        // Assert
        assertThat(gizmo.getCamera()).isNull();
        assertThat(technique.getGizmo()).isEqualTo(gizmo);
        assertThat(dragged).isFalse();
        assertThat(technique.isActive()).isFalse();
        assertThat(technique.isDragging()).isFalse();
        assertThat(gizmo.getPosition().distance(new Vector3Dd(1, 2, 3))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getTransformationMatrix().extractTranslation().distance(new Vector3Dd(1, 2, 3))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_theScaleGizmo_when_aHoveredHandleIsPressedAgain_then_hoverIsIgnoredWhileDragging()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        ScaleGizmo gizmo = new ScaleGizmo(camera);
        gizmo.setTransformationMatrix(new Matrix4x4d());
        ScaleGizmoInteractionTechnique technique = new ScaleGizmoInteractionTechnique(gizmo);

        // Action
        technique.processMousePressedEvent(mouseOver(camera, gizmo.getTipPosition(0)));
        boolean changed = technique.processMouseMovedEvent(mouseOver(camera, gizmo.getTipPosition(1)));

        // Assert
        assertThat(changed).isFalse();
        assertThat(gizmo.getCurrentSelection()).isEqualTo(ScaleGizmo.X_AXIS_GROUP);
    }

    @Test
    void given_eventsWithoutMeaning_when_processed_then_noGizmoChanges()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        TranslateGizmo translateGizmo = new TranslateGizmo(camera);
        RotateGizmo rotateGizmo = new RotateGizmo(camera);
        ScaleGizmo scaleGizmo = new ScaleGizmo(camera);
        TranslateGizmoInteractionTechnique translation = new TranslateGizmoInteractionTechnique(translateGizmo);
        RotateGizmoInteractionTechnique rotation = new RotateGizmoInteractionTechnique(rotateGizmo);
        ScaleGizmoInteractionTechnique scale = new ScaleGizmoInteractionTechnique(scaleGizmo);
        MouseEvent mouse = new MouseEvent();
        KeyEvent release = key(KeyEvent.KEY_X, 'X');

        mouse.setClicks(3);
        translateGizmo.setTransformationMatrix(new Matrix4x4d());

        // Action
        boolean wheel = translation.processMouseWheelEvent(mouse) || rotation.processMouseWheelEvent(mouse) ||
            scale.processMouseWheelEvent(mouse) || scaleGizmo.processMouseWheelEvent(mouse);
        boolean released = translation.processKeyReleasedEvent(release) || rotation.processKeyReleasedEvent(release) ||
            scale.processKeyReleasedEvent(release) || scaleGizmo.processKeyReleasedEvent(release);
        // The scale gizmo leaves the mouse to its interaction technique
        boolean direct = scaleGizmo.processMouseEvent(mouse) || scaleGizmo.processMousePressedEvent(mouse) ||
            scaleGizmo.processMouseDraggedEvent(mouse) || scaleGizmo.processMouseMovedEvent(mouse) ||
            scaleGizmo.processMouseReleasedEvent(mouse) || scaleGizmo.processMouseClickedEvent(mouse);
        boolean generic = translation.processMouseEvent(mouse);

        // Assert
        assertThat(wheel).isFalse();
        assertThat(released).isFalse();
        assertThat(direct).isFalse();
        assertThat(generic).isFalse();
        assertThat(scaleGizmo.getScale().distance(new Vector3Dd(1, 1, 1))).isCloseTo(0.0, offset(EPS));
        assertThat(translateGizmo.getPosition().length()).isCloseTo(0.0, offset(EPS));
        assertThat(translation.getGizmo()).isEqualTo(translateGizmo);
        assertThat(rotation.getGizmo()).isEqualTo(rotateGizmo);
        assertThat(translation.isCursorWrapEnabled()).isFalse();
    }

    @Test
    void given_invalidAxesOrGroups_when_used_then_theyAreRejected()
    {
        // 1. Arrange
        ScaleGizmo gizmo = new ScaleGizmo();
        Camera camera = new Camera();
        placeCamera(camera);
        RotateGizmo rotateGizmo = new RotateGizmo(camera);

        // Action / Assert
        assertThatThrownBy(() -> ScaleGizmo.groupIncludesAxis(ScaleGizmo.X_AXIS_GROUP, 3)).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> ScaleGizmo.groupIncludesAxis(ScaleGizmo.X_AXIS_GROUP, -1)).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> gizmo.getAxisDirection(3)).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> gizmo.buildBandQuad(ScaleGizmo.X_AXIS_GROUP))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> rotateGizmo.setArc(7, new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0), 0, 1)).isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_singleAxisGroups_when_askedForAxes_then_eachOneHasItsOwn()
    {
        // 1. Arrange
        int[] groups = {ScaleGizmo.X_AXIS_GROUP, ScaleGizmo.Y_AXIS_GROUP, ScaleGizmo.Z_AXIS_GROUP};

        // Action / Assert
        for ( int i = 0; i < 3; i++ ) {
            for ( int axis = 0; axis < 3; axis++ ) {
                assertThat(ScaleGizmo.groupIncludesAxis(groups[i], axis)).as("" + i).isEqualTo(i == axis);
            }
        }
    }

    @Test
    void given_theCameraRing_when_dragged_then_theGizmoTurnsAroundTheViewDirection()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        RotateGizmo gizmo = new RotateGizmo(camera);
        gizmo.setTransformationMatrix(new Matrix4x4d());
        RotateGizmoInteractionTechnique technique = new RotateGizmoInteractionTechnique(gizmo);
        Vector3Dd right = gizmo.getCameraPlaneRightDirection().multiply(gizmo.getCameraRingRadius());
        Vector3Dd up = gizmo.getCameraPlaneUpDirection().multiply(gizmo.getCameraRingRadius());
        Vector3Dd start = right.multiply(Math.cos(0.3)).add(up.multiply(Math.sin(0.3)));
        Vector3Dd end = right.multiply(Math.cos(0.8)).add(up.multiply(Math.sin(0.8)));
        Vector3Dd axis = gizmo.getCameraAxisDirection();

        // Action
        technique.processMousePressedEvent(mouseOver(camera, start));
        boolean dragged = technique.processMouseDraggedEvent(mouseOver(camera, end));
        Matrix4x4d m = gizmo.getTransformationMatrix();

        // Assert
        assertThat(dragged).isTrue();
        assertThat(gizmo.getPersistentSelection()).isEqualTo(RotateGizmo.CAMERA_RING_GROUP);
        assertThat(gizmo.getArcRing()).isEqualTo(RotateGizmo.CAMERA_RING_INDEX);
        assertThat(Math.abs(gizmo.getArcSweep())).isCloseTo(0.5, offset(0.05));
        assertThat(m.multiply(axis).distance(axis)).isCloseTo(0.0, offset(1.0e-6));
        // The trace of a rotation is 1 + 2 cos(angle)
        assertThat(m.get(0, 0) + m.get(1, 1) + m.get(2, 2)).isCloseTo(1 + 2 * Math.cos(gizmo.getArcSweep()), offset(1.0e-6));
        // Its arc is gray, as the ring when it is not selected
        double r = gizmo.getArcColor().r();
        assertThat(gizmo.getArcColor().distance(new ColorRgb(r, r, r))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_theFourthAngle_when_typed_then_theGizmoTurnsAroundTheViewDirection()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        RotateGizmo gizmo = new RotateGizmo(camera);
        gizmo.setTransformationMatrix(new Matrix4x4d());
        RotateGizmoInteractionTechnique technique = new RotateGizmoInteractionTechnique(gizmo);
        Vector3Dd axis = gizmo.getCameraAxisDirection();

        // Action
        gizmo.getInputGizmo().setSelectedField(3);
        // (a field that does not exist is not selected)
        gizmo.getInputGizmo().setSelectedField(9);
        technique.processKeyPressedEvent(key(KeyEvent.KEY_NONE, '9'));
        technique.processKeyPressedEvent(key(KeyEvent.KEY_NONE, '0'));
        boolean committed = technique.processKeyPressedEvent(key(KeyEvent.KEY_ENTER, '\0'));
        Matrix4x4d m = gizmo.getTransformationMatrix();

        // Assert
        assertThat(committed).isTrue();
        assertThat(m.multiply(axis).distance(axis)).isCloseTo(0.0, offset(1.0e-6));
        // The trace of a rotation of 90 degrees is 1
        assertThat(m.get(0, 0) + m.get(1, 1) + m.get(2, 2)).isCloseTo(1.0, offset(1.0e-6));
        // The field is relative: it goes back to zero
        assertThat(gizmo.getInputGizmo().getValue(3)).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_theCameraRing_when_changingItsWidth_then_onlyPositiveValuesAreUsed()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        RotateGizmo gizmo = new RotateGizmo(camera);

        // Action
        gizmo.setCameraRingLineWidth(7.0);
        gizmo.setCameraRingLineWidth(-1.0);
        gizmo.setBaseCameraRingLineWidth(9.0);
        gizmo.setBaseCameraRingLineWidth(0.0);
        gizmo.setTransformationMatrix(new Matrix4x4d());

        // Assert
        assertThat(gizmo.getCameraRingLineWidth()).isCloseTo(7.0, offset(0.0));
        assertThat(gizmo.getBaseCameraRingLineWidth()).isCloseTo(9.0, offset(0.0));
        assertThat(gizmo.getCameraRingLineWidthInWorldUnits()).isCloseTo(7.0 * gizmo.getCurrentScale() / gizmo.getApparentSizeInPixels(), offset(EPS));
    }

    @Test
    void given_theRotationGizmo_when_placed_then_itsCameraRingFacesTheCameraThere()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        RotateGizmo gizmo = new RotateGizmo(camera);
        Vector3Dd p = new Vector3Dd(0.5, 1, -0.5);

        // Action
        gizmo.setPosition(p);
        SimpleBody ring = gizmo.getCameraRingInstance();
        Vector3Dd axis = ring.getRotation().multiply(new Vector3Dd(0, 0, 1));

        // Assert
        assertThat(gizmo.getPosition().distance(p)).isCloseTo(0.0, offset(EPS));
        assertThat(ring.getPosition().distance(p)).isCloseTo(0.0, offset(EPS));
        assertThat(Math.abs(axis.dotProduct(gizmo.getCameraAxisDirection()))).isCloseTo(1.0, offset(1.0e-6));
    }

    @Test
    void given_aBoxOfNumbers_when_typingTooManyDigits_then_theLimitIsKept()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(2);

        // Action
        for ( int i = 0; i < 20; i++ ) {
            gizmo.processKeyPressedEvent(key(KeyEvent.KEY_5, '\0'));
        }
        int length = (int)gizmo.getEditText(0).length();
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_NONE, '.'));
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_NONE, '-'));

        // Assert
        assertThat(length).isEqualTo(12);
        assertThat(gizmo.getEditText(0)).isEqualTo("555555555555");
    }

    @Test
    void given_otherChangeRules_when_stepping_then_theyAreUsed()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(1);
        InputGizmoValueChangeRules rules = new InputGizmoValueChangeRules(2.0, 20.0, 200.0);

        // Action
        gizmo.setValueChangeRules(rules);
        gizmo.setValue(0, 5.0);
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT, '\0'));
        double small = gizmo.getValuesWithEdits()[0];
        gizmo.processKeyPressedEvent(key(KeyEvent.KEY_PAGEUP, '\0'));
        double large = gizmo.getValuesWithEdits()[0];

        // Assert
        assertThat(gizmo.getValueChangeRules().getLevelTwoStep()).isCloseTo(20.0, offset(0.0));
        assertThat(small).isCloseTo(7.0, offset(EPS));
        assertThat(large).isCloseTo(207.0, offset(EPS));
    }

    @Test
    void given_aGridSize_when_set_then_isKept()
    {
        // 1. Arrange
        InputGizmoValueChangeRules rules = new InputGizmoValueChangeRules(1.0, 10.0, 100.0);

        // Action
        rules.setGridSize(0.25);

        // Assert
        assertThat(rules.getGridSize()).isCloseTo(0.25, offset(0.0));
    }

    @Test
    void given_theReferenceFrame_when_changingItsAxes_then_onlyPositiveLengthsAreUsed()
    {
        // 1. Arrange
        ReferenceFrameGizmo gizmo = new ReferenceFrameGizmo();
        double width = gizmo.getLineWidth();

        // Action
        gizmo.setAxisLength(2.5);
        gizmo.setAxisLength(0.0);
        gizmo.applyScale(null);

        // Assert
        assertThat(gizmo.getAxisLength()).isCloseTo(2.5, offset(0.0));
        assertThat(gizmo.getLineWidth()).isCloseTo(width, offset(0.0));
    }

    @Test
    void given_noScaler_when_applyingTheScale_then_theSizesAreKept()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        TranslateGizmo translateGizmo = new TranslateGizmo(camera);
        RotateGizmo rotateGizmo = new RotateGizmo(camera);
        ScaleGizmo scaleGizmo = new ScaleGizmo(camera);

        translateGizmo.setApparentSizeInPixels(77);
        rotateGizmo.setApparentSizeInPixels(78);
        scaleGizmo.setApparentSizeInPixels(79);

        // Action
        translateGizmo.applyScale(null);
        rotateGizmo.applyScale(null);
        scaleGizmo.applyScale(null);

        // Assert
        assertThat(translateGizmo.getApparentSizeInPixels()).isEqualTo(77);
        assertThat(rotateGizmo.getApparentSizeInPixels()).isEqualTo(78);
        assertThat(scaleGizmo.getApparentSizeInPixels()).isEqualTo(79);
    }
}
