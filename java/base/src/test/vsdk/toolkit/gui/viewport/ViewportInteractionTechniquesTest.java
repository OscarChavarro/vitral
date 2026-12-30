package vsdk.toolkit.gui.viewport;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.gui.gizmo.RotateGizmo;
import vsdk.toolkit.gui.gizmo.ScaleGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the set of techniques of a viewport: each kind of event must reach
the camera, the quality configuration or the gizmo it is meant for, and only
that one.
*/
class ViewportInteractionTechniquesTest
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
        event.setButton(MouseEvent.BUTTON1);
        event.setModifiers(MouseEvent.BUTTON1_DOWN_MASK);
        return event;
    }

    @Test
    void given_cameraEvents_when_processed_then_theCurrentCameraMoves()
    {
        // 1. Arrange
        Camera firstCamera = new Camera();
        Camera secondCamera = new Camera();
        RendererConfiguration quality = new RendererConfiguration();
        placeCamera(firstCamera);
        placeCamera(secondCamera);
        ViewportInteractionTechniques techniques = new ViewportInteractionTechniques(firstCamera, quality);

        // Action
        boolean keyProcessed = techniques.processCameraKeyPressedEvent(key(KeyEvent.KEY_X, 'X'));
        Vector3Dd afterKey = firstCamera.getPosition();
        techniques.setCamera(secondCamera);
        techniques.processCameraKeyPressedEvent(key(KeyEvent.KEY_Z, 'Z'));

        // Assert
        // (steps of 0.25 along the axis)
        assertThat(keyProcessed).isTrue();
        assertThat(afterKey.distance(new Vector3Dd(5.25, -6, 4))).isCloseTo(0.0, offset(EPS));
        assertThat(firstCamera.getPosition().distance(new Vector3Dd(5.25, -6, 4))).isCloseTo(0.0, offset(EPS));
        assertThat(secondCamera.getPosition().distance(new Vector3Dd(5, -6, 4.25))).isCloseTo(0.0, offset(EPS));
        assertThat(techniques.getCameraController().getCamera()).isEqualTo(secondCamera);
    }

    @Test
    void given_cameraMouseEvents_when_dragged_then_theCameraTurnsInPlace()
    {
        // 1. Arrange
        Camera camera = new Camera();
        RendererConfiguration quality = new RendererConfiguration();
        MouseEvent event = new MouseEvent();
        MouseEvent wheel = new MouseEvent();
        placeCamera(camera);
        ViewportInteractionTechniques techniques = new ViewportInteractionTechniques(camera, quality);
        Vector3Dd front = camera.getFront();
        double fov = camera.getFov();

        event.setX(100);
        event.setY(100);
        event.setModifiers(MouseEvent.BUTTON1_DOWN_MASK);
        wheel.setClicks(1);

        // Action
        boolean changedBeforeTheDrag = techniques.processCameraMouseMovedEvent(event) ||
            techniques.processCameraMousePressedEvent(event) ||
            techniques.processCameraKeyReleasedEvent(key(KeyEvent.KEY_X, 'X'));
        event.setX(104);
        boolean dragged = techniques.processCameraMouseDraggedEvent(event);
        camera.updateVectors();
        boolean changedAfterTheDrag = techniques.processCameraMouseReleasedEvent(event) ||
            techniques.processCameraMouseClickedEvent(event);
        boolean wheelProcessed = techniques.processCameraMouseWheelEvent(wheel);

        // Assert
        // (0.01 radians per pixel)
        assertThat(changedBeforeTheDrag).isFalse();
        assertThat(dragged).isTrue();
        assertThat(changedAfterTheDrag).isFalse();
        assertThat(camera.getFront().dotProduct(front)).isCloseTo(Math.cos(0.04), offset(1.0e-6));
        assertThat(camera.getPosition().distance(new Vector3Dd(5, -6, 4))).isCloseTo(0.0, offset(EPS));
        assertThat(wheelProcessed).isTrue();
        assertThat(Math.abs(camera.getFov() - fov)).isGreaterThan(EPS);
    }

    @Test
    void given_qualityKeys_when_processed_then_theCurrentConfigurationChanges()
    {
        // 1. Arrange
        Camera camera = new Camera();
        RendererConfiguration first = new RendererConfiguration();
        RendererConfiguration second = new RendererConfiguration();
        placeCamera(camera);
        ViewportInteractionTechniques techniques = new ViewportInteractionTechniques(camera, first);
        boolean wires = first.isWiresSet();

        // Action
        boolean processed = techniques.processQualityKeyPressedEvent(key(KeyEvent.KEY_F2, '\0'));
        techniques.setRendererConfiguration(second);
        techniques.getQualityController().processKeyPressedEvent(key(KeyEvent.KEY_F3, '\0'));

        // Assert
        assertThat(processed).isTrue();
        assertThat(first.isWiresSet()).isEqualTo(!wires);
        assertThat(second.isWiresSet()).isEqualTo(wires);
        assertThat(second.isSurfacesSet()).isNotEqualTo(first.isSurfacesSet());
    }

    @Test
    void given_theTranslationTechnique_when_draggingTheXAxis_then_onlyTheTranslationGizmoMoves()
    {
        // 1. Arrange
        Camera camera = new Camera();
        RendererConfiguration quality = new RendererConfiguration();
        Viewport viewport = new Viewport();
        placeCamera(camera);
        ViewportInteractionTechniques techniques = new ViewportInteractionTechniques(camera, quality);
        TranslateGizmo gizmo = techniques.getTranslationGizmo();
        gizmo.setTransformationMatrix(new Matrix4x4d());
        techniques.getScaleGizmo().setTransformationMatrix(new Matrix4x4d());
        double length = 0.55 * gizmo.getCurrentScale();
        MouseEvent start = mouseOver(camera, new Vector3Dd(length, 0, 0));
        MouseEvent end = mouseOver(camera, new Vector3Dd(length + 1.0, 0, 0));

        // Action
        techniques.setTranslationCursorWrapEnabled(false);
        techniques.processTranslationMouseMovedEvent(start);
        boolean active = techniques.getTranslationTechnique().isActive();
        boolean pressChanged = techniques.processTranslationMousePressedEvent(start, viewport);
        Viewport dragViewport = techniques.getTranslationDragViewport();
        boolean dragged = techniques.processTranslationMouseDraggedEvent(end);
        techniques.processTranslationMouseReleasedEvent(end);

        // Assert
        assertThat(active).isTrue();
        assertThat(pressChanged).isFalse();
        assertThat(dragViewport).isEqualTo(viewport);
        assertThat(dragged).isTrue();
        // (pixels are rounded: the camera is at 9 units)
        assertThat(gizmo.getPosition().x()).isCloseTo(1.0, offset(0.05));
        assertThat(gizmo.getPosition().y()).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getPosition().z()).isCloseTo(0.0, offset(EPS));
        assertThat(techniques.getTranslationInputGizmo().getValue(0)).isCloseTo(gizmo.getPosition().x(), offset(EPS));
        assertThat(techniques.getTranslationDragViewport()).isNull();
        assertThat(techniques.consumeTranslationCursorWarp()).isNull();
        assertThat(techniques.getScaleGizmo().getPosition().length()).isCloseTo(0.0, offset(EPS));
        assertThat(camera.getPosition().distance(new Vector3Dd(5, -6, 4))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_theTranslationTechnique_when_clickedOrTyped_then_theAxisAndThePositionChange()
    {
        // 1. Arrange
        Camera camera = new Camera();
        RendererConfiguration quality = new RendererConfiguration();
        placeCamera(camera);
        ViewportInteractionTechniques techniques = new ViewportInteractionTechniques(camera, quality);
        TranslateGizmo gizmo = techniques.getTranslationGizmo();
        gizmo.setTransformationMatrix(new Matrix4x4d());
        MouseEvent overZ = mouseOver(camera, new Vector3Dd(0, 0, 0.55 * gizmo.getCurrentScale()));

        // Action
        techniques.processTranslationMouseMovedEvent(overZ);
        techniques.processTranslationMousePressedEvent(overZ);
        techniques.processTranslationMouseClickedEvent(overZ);
        boolean typed = techniques.processTranslationKeyPressedEvent(key(KeyEvent.KEY_Y, 'Y'));

        // Assert
        assertThat(gizmo.getPersistentSelection()).isEqualTo(TranslateGizmo.Z_AXIS_GROUP);
        assertThat(typed).isTrue();
        assertThat(gizmo.getPosition().y()).isGreaterThan(0.0);
        assertThat(gizmo.getPosition().x()).isCloseTo(0.0, offset(EPS));
        assertThat(techniques.isTranslationInputGizmoKey(key(KeyEvent.KEY_NONE, '7'))).isTrue();
        assertThat(techniques.isTranslationInputGizmoKey(key(KeyEvent.KEY_q, 'q'))).isFalse();
    }

    @Test
    void given_theRotationTechnique_when_draggingARing_then_turnsAroundItsAxis()
    {
        // 1. Arrange
        Camera camera = new Camera();
        RendererConfiguration quality = new RendererConfiguration();
        Viewport viewport = new Viewport();
        placeCamera(camera);
        ViewportInteractionTechniques techniques = new ViewportInteractionTechniques(camera, quality);
        RotateGizmo gizmo = techniques.getRotateGizmo();
        gizmo.setTransformationMatrix(new Matrix4x4d());
        double radius = gizmo.getRingRadius();
        // Over the ring of the z axis, on the side seen by the camera
        MouseEvent start = mouseOver(camera, new Vector3Dd(radius * Math.cos(-0.3), radius * Math.sin(-0.3), 0));
        MouseEvent end = mouseOver(camera, new Vector3Dd(radius * Math.cos(-0.7), radius * Math.sin(-0.7), 0));

        // Action
        techniques.processRotationMouseMovedEvent(start);
        boolean active = techniques.getRotationTechnique().isActive();
        boolean pressChanged = techniques.processRotationMousePressedEvent(start, viewport);
        Viewport dragViewport = techniques.getRotationDragViewport();
        boolean dragged = techniques.processRotationMouseDraggedEvent(end);
        techniques.processRotationMouseReleasedEvent(end);
        techniques.processRotationMouseClickedEvent(end);
        Matrix4x4d m = gizmo.getTransformationMatrix();

        // Assert
        assertThat(active).isTrue();
        assertThat(pressChanged).isFalse();
        assertThat(dragViewport).isEqualTo(viewport);
        assertThat(dragged).isTrue();
        assertThat(techniques.getRotationDragViewport()).isNull();
        assertThat(gizmo.getPersistentSelection()).isEqualTo(RotateGizmo.Z_RING_GROUP);
        // The z axis is kept, and the others turn
        assertThat(m.get(2, 2)).isCloseTo(1.0, offset(EPS));
        assertThat(Math.abs(m.get(1, 0))).isGreaterThan(0.1);
    }

    @Test
    void given_theRotationTechnique_when_typingAnAngle_then_itsInputGizmoIsUsed()
    {
        // 1. Arrange
        Camera camera = new Camera();
        RendererConfiguration quality = new RendererConfiguration();
        placeCamera(camera);
        ViewportInteractionTechniques techniques = new ViewportInteractionTechniques(camera, quality);
        techniques.getRotateGizmo().setTransformationMatrix(new Matrix4x4d());
        MouseEvent outside = new MouseEvent();

        // Action
        techniques.processRotationMousePressedEvent(outside);
        techniques.processRotateKeyPressedEvent(key(KeyEvent.KEY_NONE, '9'));
        techniques.processRotateKeyPressedEvent(key(KeyEvent.KEY_NONE, '0'));
        boolean committed = techniques.processRotateKeyPressedEvent(key(KeyEvent.KEY_ENTER, '\0'));
        Matrix4x4d m = techniques.getRotateGizmo().getTransformationMatrix();

        // Assert
        // (90 degrees around the x axis turns y into z)
        assertThat(techniques.isRotationInputGizmoKey(key(KeyEvent.KEY_NONE, '9'))).isTrue();
        assertThat(committed).isTrue();
        assertThat(techniques.getRotationInputGizmo().getValue(0)).isCloseTo(90.0, offset(1.0e-6));
        assertThat(m.get(0, 0)).isCloseTo(1.0, offset(EPS));
        assertThat(Math.abs(m.get(2, 1))).isCloseTo(1.0, offset(EPS));
    }

    @Test
    void given_theScaleTechnique_when_draggingTheXAxis_then_onlyThatFactorGrows()
    {
        // 1. Arrange
        Camera camera = new Camera();
        RendererConfiguration quality = new RendererConfiguration();
        Viewport viewport = new Viewport();
        placeCamera(camera);
        ViewportInteractionTechniques techniques = new ViewportInteractionTechniques(camera, quality);
        ScaleGizmo gizmo = techniques.getScaleGizmo();
        gizmo.setTransformationMatrix(new Matrix4x4d());
        MouseEvent start = mouseOver(camera, gizmo.getTipPosition(0));
        MouseEvent end = mouseOver(camera, gizmo.getTipPosition(0).multiply(1.5));

        // Action
        techniques.processScaleMouseMovedEvent(start);
        boolean active = techniques.getScaleTechnique().isActive();
        boolean pressChanged = techniques.processScaleMousePressedEvent(start, viewport);
        Viewport dragViewport = techniques.getScaleDragViewport();
        boolean dragged = techniques.processScaleMouseDraggedEvent(end);
        techniques.processScaleMouseReleasedEvent(end);
        techniques.processScaleMouseClickedEvent(end);

        // Assert
        assertThat(active).isTrue();
        assertThat(pressChanged).isFalse();
        assertThat(dragViewport).isEqualTo(viewport);
        assertThat(dragged).isTrue();
        assertThat(techniques.getScaleDragViewport()).isNull();
        assertThat(techniques.getScaleInputGizmo().getValue(0)).isGreaterThan(techniques.getScaleInputGizmo().getValue(1) * 1.2);
        assertThat(techniques.getScaleInputGizmo().getValue(1)).isCloseTo(techniques.getScaleInputGizmo().getValue(2), offset(EPS));
    }

    @Test
    void given_theScaleTechnique_when_typingAFactor_then_itsInputGizmoIsUsed()
    {
        // 1. Arrange
        Camera camera = new Camera();
        RendererConfiguration quality = new RendererConfiguration();
        placeCamera(camera);
        ViewportInteractionTechniques techniques = new ViewportInteractionTechniques(camera, quality);
        techniques.getScaleGizmo().setTransformationMatrix(new Matrix4x4d());
        MouseEvent outside = new MouseEvent();

        // Action
        techniques.processScaleMousePressedEvent(outside);
        boolean isInputKey = techniques.isScaleInputGizmoKey(key(KeyEvent.KEY_NONE, '3'));
        techniques.processScaleKeyPressedEvent(key(KeyEvent.KEY_NONE, '3'));

        // Assert
        assertThat(isInputKey).isTrue();
        assertThat(techniques.getScaleInputGizmo().getValuesWithEdits()[0]).isCloseTo(3.0, offset(EPS));
    }
}
