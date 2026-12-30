package vsdk.toolkit.gui.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.gui.viewport.Viewport;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Complements `CameraControlGizmoTest`: the place of the gizmo in a viewport,
the regions that are not in the cube, and the gestures and animations that
are interrupted or do nothing.
*/
class CameraControlGizmoPlacementTest
{
    private static final double EPS = 1.0e-9;

    private static Matrix4x4d rotationOf(Vector3Dd front, Vector3Dd up)
    {
        return CameraControlGizmo.createCameraRotation(front, up);
    }

    /// Places the camera at (0, -5, 0), looking at the origin with Z up
    private static void placeCamera(Camera camera)
    {
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.setRotation(rotationOf(new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1)));
        camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
    }

    private static MouseEvent mouse(int x, int y)
    {
        MouseEvent event = new MouseEvent();

        event.setX(x);
        event.setY(y);
        event.setButton(MouseEvent.BUTTON1);
        return event;
    }

    @Test
    void given_aWideViewport_when_placed_then_isAtItsUpperRightCorner()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();

        // Action
        gizmo.placeInViewport(800, 100, 20, null);

        // Assert
        // (110 pixels, with a margin of 6)
        assertThat(gizmo.getSizeInPixels()).isEqualTo(110);
        assertThat(gizmo.getHudX()).isEqualTo(800 - 6 - 110);
        assertThat(gizmo.getHudY()).isEqualTo(6);
        assertThat(gizmo.containsPixel(684, 6)).isTrue();
        assertThat(gizmo.containsPixel(793, 115)).isTrue();
        assertThat(gizmo.containsPixel(794, 115)).isFalse();
        assertThat(gizmo.containsPixel(793, 116)).isFalse();
    }

    @Test
    void given_aNarrowViewport_when_placed_then_isBelowTheTitle()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();

        // Action
        gizmo.placeInViewport(200, 100, 20, null);

        // Assert
        assertThat(gizmo.getHudX()).isEqualTo(200 - 6 - 110);
        assertThat(gizmo.getHudY()).isEqualTo(20 + 6);
    }

    @Test
    void given_aViewportInAHighResolutionScreen_when_placed_then_usesItsCameraAndTheScale()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();
        Viewport viewport = new Viewport();
        ViewportElementScaler scaler = new ViewportElementScaler();

        scaler.setScreenResolution(2048, 1536);
        viewport.updatePixelArea(806, 606);
        viewport.setTitleArea(5, 5, 500, 30);
        viewport.setActiveCamera(viewport.getTopCamera());

        // Action
        gizmo.placeInViewport(viewport, scaler);

        // Assert
        // (scale of 2; the title ends at the pixel (505, 35))
        assertThat(gizmo.getCamera()).isEqualTo(viewport.getTopCamera());
        assertThat(gizmo.getSizeInPixels()).isEqualTo(220);
        assertThat(gizmo.getHudX()).isEqualTo(800 - 12 - 220);
        assertThat(gizmo.getHudY()).isEqualTo(12);
        viewport.setTitleArea(5, 5, 560, 30);
        gizmo.placeInViewport(viewport, scaler);
        assertThat(gizmo.getHudY()).isEqualTo(35 + 12);
    }

    @Test
    void given_aBaseSize_when_placed_then_isUsedAndNotTooSmall()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();
        ViewportElementScaler scaler = new ViewportElementScaler();

        // Action
        gizmo.setBaseSizeInPixels(50);
        gizmo.placeInViewport(800, 0, 0, null);
        int size = gizmo.getSizeInPixels();
        gizmo.setBaseSizeInPixels(4);
        gizmo.placeInViewport(800, 0, 0, scaler);

        // Assert
        assertThat(size).isEqualTo(50);
        assertThat(gizmo.getBaseSizeInPixels()).isEqualTo(4);
        assertThat(gizmo.getSizeInPixels()).isEqualTo(16);
    }

    @Test
    void given_aHiddenGizmo_when_picked_then_nothingIsFound()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();
        Camera camera = new Camera();

        placeCamera(camera);
        gizmo.setCamera(camera);
        gizmo.placeInViewport(400, 0, 0, null);
        int x = gizmo.getHudX() + 55;
        int y = gizmo.getHudY() + 55;
        int visibleRegion = gizmo.pickRegion(x, y);

        // Action
        gizmo.setVisible(false);

        // Assert
        assertThat(visibleRegion).isEqualTo(gizmo.findRegion(0, -1, 0));
        assertThat(gizmo.isVisible()).isFalse();
        assertThat(gizmo.containsPixel(x, y)).isFalse();
        assertThat(gizmo.pickRegion(x, y)).isEqualTo(CameraControlGizmo.NO_REGION);
    }

    @Test
    void given_regionsOutOfTheCube_when_described_then_haveTheirOwnKind()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();

        // Action / Assert
        assertThat(gizmo.findRegion(0, 0, 0)).isEqualTo(CameraControlGizmo.NO_REGION);
        assertThat(gizmo.getRegionKind(CameraControlGizmo.NO_REGION)).isEqualTo(CameraControlGizmo.KIND_NONE);
        assertThat(gizmo.getRegionKind(27)).isEqualTo(CameraControlGizmo.KIND_NONE);
        assertThat(gizmo.getRegionKind(CameraControlGizmo.COMPASS_REGION)).isEqualTo(CameraControlGizmo.KIND_COMPASS);
        assertThat(gizmo.regionName(CameraControlGizmo.COMPASS_REGION)).isEqualTo("Compass");
        assertThat(gizmo.regionName(CameraControlGizmo.NO_REGION)).isEqualTo("None");
        // Only the faces have a label
        assertThat(gizmo.getFaceLabel(gizmo.findRegion(1, 1, 0))).isNullOrEmpty();
    }

    @Test
    void given_everyRegion_when_readingItsComponents_then_theyFindItBack()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();

        // Action / Assert
        for ( int region = 0; region < 26; region++ ) {
            int[] c = gizmo.getRegionDirectionComponents(region);
            assertThat(gizmo.findRegion(c[0], c[1], c[2])).isEqualTo(region);
            assertThat(gizmo.getRegionDirection(region).distance(new Vector3Dd(c[0], c[1], c[2]).normalized())).isCloseTo(0.0, offset(EPS));
        }
    }

    @Test
    void given_theOpacity_when_theGizmoIsInactive_then_itsPartsUseIt()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();

        // Action
        gizmo.setInactiveOpacity(0.25);
        double inactive = gizmo.getParts().get(0).getMaterial().getOpacity();
        gizmo.setActive(true);
        double active = gizmo.getParts().get(0).getMaterial().getOpacity();
        gizmo.setVolatileSelection(0);

        // Assert
        assertThat(gizmo.getInactiveOpacity()).isCloseTo(0.25, offset(0.0));
        assertThat(inactive).isCloseTo(0.25, offset(EPS));
        assertThat(active).isCloseTo(1.0, offset(EPS));
        assertThat(gizmo.getParts().get(0).getMaterial().getDiffuse().distance(gizmo.getHighlightColor())).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_aFrontAlongTheUpDirection_when_creatingARotation_then_thereIsNone()
    {
        // Action
        boolean created =
            CameraControlGizmo.createCameraRotation(new Vector3Dd(0, 0, 2), new Vector3Dd(0, 0, 1)) != null;

        // Assert
        assertThat(created).isFalse();
    }

    @Test
    void given_aHoveredGizmo_when_theCursorExits_then_itIsNotActive()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();
        Camera camera = new Camera();
        placeCamera(camera);
        gizmo.setCamera(camera);
        gizmo.placeInViewport(400, 0, 0, null);
        CameraControlGizmoInteractionTechnique technique = new CameraControlGizmoInteractionTechnique(gizmo);

        technique.processMouseMovedEvent(mouse(gizmo.getHudX() + 55, gizmo.getHudY() + 55));
        boolean activeBefore = technique.isActive();

        // Action
        boolean changed = technique.processMouseExitedEvent();
        boolean changedAgain = technique.processMouseExitedEvent();

        // Assert
        assertThat(activeBefore).isTrue();
        assertThat(changed).isTrue();
        assertThat(changedAgain).isFalse();
        assertThat(technique.isActive()).isFalse();
        assertThat(gizmo.getVolatileSelection()).isEqualTo(CameraControlGizmo.NO_REGION);
    }

    @Test
    void given_eventsOutOfAGesture_when_processed_then_theCameraIsKept()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();
        Camera camera = new Camera();
        placeCamera(camera);
        gizmo.setCamera(camera);
        gizmo.placeInViewport(400, 0, 0, null);
        CameraControlGizmoInteractionTechnique technique = new CameraControlGizmoInteractionTechnique(gizmo);

        // Action
        boolean pressedOutside = technique.processMousePressedEvent(mouse(5, 300));
        boolean dragged = technique.processMouseDraggedEvent(mouse(50, 300));
        boolean released = technique.processMouseReleasedEvent(mouse(50, 300));

        // Assert
        assertThat(pressedOutside).isFalse();
        assertThat(dragged).isFalse();
        assertThat(released).isFalse();
        assertThat(technique.isGestureInCourse()).isFalse();
        assertThat(camera.getPosition().distance(new Vector3Dd(0, -5, 0))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_aPress_when_theCursorMovesLittle_then_theCameraIsKept()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();
        Camera camera = new Camera();
        placeCamera(camera);
        gizmo.setCamera(camera);
        gizmo.placeInViewport(400, 0, 0, null);
        CameraControlGizmoInteractionTechnique technique = new CameraControlGizmoInteractionTechnique(gizmo);
        int x = gizmo.getHudX() + 55;
        int y = gizmo.getHudY() + 55;

        // Action
        boolean pressed = technique.processMousePressedEvent(mouse(x, y));
        boolean moved = technique.processMouseMovedEvent(mouse(5, 300));
        boolean exited = technique.processMouseExitedEvent();
        boolean dragged = technique.processMouseDraggedEvent(mouse(x + 1, y));

        // Assert
        // (it is not a drag yet, and the gizmo is active until the release)
        assertThat(pressed).isTrue();
        assertThat(moved).isFalse();
        assertThat(exited).isFalse();
        assertThat(dragged).isFalse();
        assertThat(technique.isGestureInCourse()).isTrue();
        assertThat(technique.isActive()).isTrue();
        assertThat(camera.getPosition().distance(new Vector3Dd(0, -5, 0))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_anAnimation_when_cancelled_then_theCameraStaysWhereItIs()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();
        Camera camera = new Camera();
        placeCamera(camera);
        gizmo.setCamera(camera);
        CameraControlGizmoInteractionTechnique technique = new CameraControlGizmoInteractionTechnique(gizmo);

        // Action
        technique.setAnimationDurationInSeconds(2.0);
        boolean started = technique.animateToRegion(gizmo.findRegion(1, 0, 0));
        technique.advanceAnimation(0);
        technique.advanceAnimation(1000000000L);
        Vector3Dd halfway = camera.getPosition();
        technique.cancelAnimation();
        boolean advanced = technique.advanceAnimation(2000000000L);

        // Assert
        // From the front to the right side, at the middle of the quarter turn
        assertThat(technique.getGizmo()).isEqualTo(gizmo);
        assertThat(technique.getAnimationDurationInSeconds()).isCloseTo(2.0, offset(0.0));
        assertThat(started).isTrue();
        assertThat(halfway.distance(new Vector3Dd(1, -1, 0).normalized().multiply(5))).isCloseTo(0.0, offset(1.0e-6));
        assertThat(advanced).isFalse();
        assertThat(technique.isAnimating()).isFalse();
        assertThat(camera.getPosition().distance(halfway)).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_noCameraOrRegion_when_animating_then_nothingStarts()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = new CameraControlGizmo();
        CameraControlGizmoInteractionTechnique technique = new CameraControlGizmoInteractionTechnique(gizmo);
        Camera camera = new Camera();

        // Action
        boolean withoutCamera = technique.animateToRegion(0);
        placeCamera(camera);
        gizmo.setCamera(camera);
        boolean withoutRegion = technique.animateToRegion(CameraControlGizmo.NO_REGION);
        boolean toTheCompass = technique.animateToRegion(CameraControlGizmo.COMPASS_REGION);

        // Assert
        assertThat(withoutCamera).isFalse();
        assertThat(withoutRegion).isFalse();
        assertThat(toTheCompass).isFalse();
        assertThat(technique.isAnimating()).isFalse();
    }

    @Test
    void given_theCurrentRotationAsTarget_when_animated_then_theCameraDoesNotMove()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera);
        CameraControlGizmoAnimation animation = new CameraControlGizmoAnimation(camera, camera.getRotation(), 1.0);

        // Action
        boolean firstStep = animation.advance(0);
        boolean halfStep = animation.advance(500000000L);

        // Assert
        assertThat(animation.getCamera()).isEqualTo(camera);
        assertThat(animation.getAngle()).isCloseTo(0.0, offset(0.0));
        assertThat(firstStep).isTrue();
        assertThat(halfStep).isTrue();
        assertThat(animation.isRunning()).isTrue();
        assertThat(camera.getPosition().distance(new Vector3Dd(0, -5, 0))).isCloseTo(0.0, offset(EPS));
        animation.cancel();
        assertThat(animation.isRunning()).isFalse();
        assertThat(animation.advance(600000000L)).isFalse();
    }

    @Test
    void given_halfTurns_when_animated_then_theyGoAroundTheirAxis()
    {
        // 1. Arrange
        Vector3Dd[] axes = {new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1)};

        for ( int i = 0; i < 3; i++ ) {
            Camera camera = new Camera();
            placeCamera(camera);
            Matrix4x4d start = camera.getRotation();
            Matrix4x4d target = new Matrix4x4d().axisRotation(Math.PI, axes[i]).multiply(start);
            CameraControlGizmoAnimation animation = new CameraControlGizmoAnimation(camera, target, 1.0);

            // Action
            animation.advance(0);
            animation.advance(500000000L);
            // The rotation done until the middle of the animation
            Matrix4x4d half = camera.getRotation().multiply(start.transpose());
            animation.advance(1000000000L);
            Matrix4x4d whole = camera.getRotation().multiply(start.transpose());

            // Assert
            assertThat(animation.getAngle()).as("" + i).isCloseTo(Math.PI, offset(1.0e-6));
            assertThat(half.multiply(axes[i]).distance(axes[i])).as("" + i).isCloseTo(0.0, offset(1.0e-6));
            assertThat(half.get(0, 0) + half.get(1, 1) + half.get(2, 2)).as("" + i).isCloseTo(1.0, offset(1.0e-6));
            assertThat(whole.multiply(axes[i]).distance(axes[i])).as("" + i).isCloseTo(0.0, offset(1.0e-6));
            assertThat(whole.get(0, 0) + whole.get(1, 1) + whole.get(2, 2)).as("" + i).isCloseTo(-1.0, offset(1.0e-6));
            assertThat(animation.isRunning()).as("" + i).isFalse();
        }
    }
}
