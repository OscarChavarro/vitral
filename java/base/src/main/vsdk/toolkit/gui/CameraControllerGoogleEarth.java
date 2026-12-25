package vsdk.toolkit.gui;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

/**
Flies the camera over the ground plane z = 0, in the style of Google Earth.

Mouse: dragging moves the camera so the point of the ground under the
mouse follows it; the wheel raises (forward) or lowers (backward) it.

Keys: z and Z lower and raise it, the arrows turn it (yaw and pitch, by an
angle that depends on the field of view), S and s roll it 5 degrees, x/X
and y/Y move it along the axes by the last height step, N/n and F/f move
the near and far planes by 0.5, A/a and p change the view volume as in
`CameraController`, and i prints it.

A height step is a tenth of the power of ten nearest to the height, and
the camera stays between `MINIMUM_HEIGHT` and `MAXIMUM_HEIGHT`; when its
height changes, the near and far planes follow the height before it.
*/
public class CameraControllerGoogleEarth extends CameraController {
    /** Lowest height that the camera goes down to */
    public static final double MINIMUM_HEIGHT = 12;

    /** Height that the camera stays under */
    public static final double MAXIMUM_HEIGHT = 1.0e24;

    private Camera camera;
    private double jumpStep;
    private int xOld;
    private int yOld;

    public CameraControllerGoogleEarth(Camera camera)
    {
        this.camera = camera;
        jumpStep = 0.00000000000000001;
    }

    /**
    @return the distance that the keys x/X and y/Y move the camera: the
    last height step
    */
    public double getJumpStep()
    {
        return jumpStep;
    }

    @Override
    public boolean processMousePressedEvent(MouseEvent e)
    {
        xOld = e.getX();
        yOld = e.getY();
        camera.updateVectors();
        return false;
    }

    @Override
    public boolean processMouseReleasedEvent(MouseEvent e)
    {
        return false;
    }

    @Override
    public boolean processMouseClickedEvent(MouseEvent e)
    {
        return false;
    }

    @Override
    public boolean processMouseMovedEvent(MouseEvent e)
    {
        return false;
    }

    /**
    @return the point where the ray of the pixel hits the ground plane, or
    null if it does not
    */
    private Vector3Dd groundPoint(int x, int y)
    {
        InfinitePlane ground =
            new InfinitePlane(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 0));
        Ray hit = ground.doIntersectionFirstHit(new CameraRaySampler(camera).generateRay(x, y));
        if ( hit == null ) {
            return null;
        }
        return hit.getOrigin().add(hit.getDirection().multiply(hit.getT()));
    }

    @Override
    public boolean processMouseDraggedEvent(MouseEvent e)
    {
        Vector3Dd pointA = groundPoint(xOld, yOld);
        Vector3Dd pointB = groundPoint(e.getX(), e.getY());
        if ( pointA == null || pointB == null ) {
            return false;
        }

        Vector3Dd d = pointB.subtract(pointA);
        Vector3Dd currentPosition = camera.getPosition();
        camera.setPosition(new Vector3Dd(
            currentPosition.x() - d.x(),
            currentPosition.y() - d.y(),
            currentPosition.z()));

        xOld = e.getX();
        yOld = e.getY();
        return true;
    }

    /**
    @return a tenth of the power of ten nearest to the height (which must
    be positive)
    */
    private static double heightStep(double height)
    {
        return Math.pow(10, Math.floor(Math.log10(height) + 0.5) - 1);
    }

    /**
    Moves the camera, and its focused position, up by the given distance
    (down for a negative one), and sets the near and far planes to 0.1 and
    110 times the height before the change.
    */
    private void changeHeight(double change)
    {
        Vector3Dd eyePosition = camera.getPosition();
        Vector3Dd focusedPosition = camera.getFocusedPosition();
        double height = eyePosition.z();

        camera.setNearPlaneDistance(height * 0.1);
        camera.setFarPlaneDistance(height * 110);
        setPose(camera, eyePosition.withZ(height + change),
            focusedPosition.withZ(focusedPosition.z() + change),
            camera.getRotation());
    }

    /**
    Raises (for a positive direction) or lowers the camera by one height
    step.
    @return false, changing nothing, if the camera is not over the ground,
    or if it would leave the range of heights
    */
    private boolean stepHeight(int direction)
    {
        double height = camera.getPosition().z();
        if ( !(height > 0) ) {
            return false;
        }
        jumpStep = heightStep(height);
        double newHeight = height + direction * jumpStep;
        if ( newHeight < MINIMUM_HEIGHT || newHeight >= MAXIMUM_HEIGHT ) {
            return false;
        }
        changeHeight(direction * jumpStep);
        return true;
    }

    @Override
    public boolean processMouseWheelEvent(MouseEvent e)
    {
        if ( e.getClicks() > 0 ) {
            return stepHeight(1);
        }
        if ( e.getClicks() < 0 ) {
            return stepHeight(-1);
        }
        return false;
    }

    @Override
    public Camera getCamera()
    {
        return camera;
    }

    @Override
    public void setCamera(Camera camera)
    {
        this.camera = camera;
    }

    /**
    Turns the camera, in place, by the given changes of its Euler angles.
    */
    private void turn(double yawChange, double pitchChange, double rollChange)
    {
        setPose(camera, camera.getPosition(), camera.getFocusedPosition(),
            turned(camera.getRotation(), yawChange, pitchChange, rollChange));
    }

    @Override
    public boolean processKeyPressedEvent(KeyEvent keyEvent)
    {
        double angleStep = angleStepForFov(camera.getFov());

        switch ( keyEvent.getKeycode() ) {
          case KeyEvent.KEY_UP:
            turn(0, -angleStep, 0);
            return true;
          case KeyEvent.KEY_DOWN:
            turn(0, angleStep, 0);
            return true;
          case KeyEvent.KEY_LEFT:
            turn(angleStep, 0, 0);
            return true;
          case KeyEvent.KEY_RIGHT:
            turn(-angleStep, 0, 0);
            return true;
          case KeyEvent.KEY_S:
            turn(0, 0, -Math.toRadians(5));
            return true;
          case KeyEvent.KEY_s:
            turn(0, 0, Math.toRadians(5));
            return true;

          case KeyEvent.KEY_x:
            translate(camera, -jumpStep, 0, 0);
            return true;
          case KeyEvent.KEY_X:
            translate(camera, jumpStep, 0, 0);
            return true;
          case KeyEvent.KEY_y:
            translate(camera, 0, -jumpStep, 0);
            return true;
          case KeyEvent.KEY_Y:
            translate(camera, 0, jumpStep, 0);
            return true;
          case KeyEvent.KEY_z:
            return stepHeight(-1);
          case KeyEvent.KEY_Z:
            return stepHeight(1);

          case KeyEvent.KEY_N:
            camera.setNearPlaneDistance(camera.getNearPlaneDistance() + 0.5);
            return true;
          case KeyEvent.KEY_n:
            camera.setNearPlaneDistance(camera.getNearPlaneDistance() - 0.5);
            return true;
          case KeyEvent.KEY_F:
            camera.setFarPlaneDistance(camera.getFarPlaneDistance() + 0.5);
            return true;
          case KeyEvent.KEY_f:
            camera.setFarPlaneDistance(camera.getFarPlaneDistance() - 0.5);
            return true;

          case KeyEvent.KEY_i:
            System.out.println(camera);
            return false;

          default:
            return changeViewVolumeWithKey(camera, keyEvent.getKeycode());
        }
    }

    @Override
    public boolean processKeyReleasedEvent(KeyEvent keyEvent)
    {
        return false;
    }

    /**
    The keys move the camera by the height step: the delta movement is not
    used.
    */
    @Override
    public void setDeltaMovement(double factor)
    {
    }

    /**
    Raises the camera by the given distance, below `MAXIMUM_HEIGHT`, and
    fits the near and far planes to the height before it.
    */
    public void zoomOut(double jumpValue)
    {
        if ( camera.getPosition().z() + jumpValue < MAXIMUM_HEIGHT ) {
            changeHeight(jumpValue);
        }
    }

    /**
    Lowers the camera by the given distance, down to `MINIMUM_HEIGHT`, and
    fits the near and far planes to the height before it.
    */
    public void zoomIn(double jumpValue)
    {
        if ( camera.getPosition().z() - jumpValue >= MINIMUM_HEIGHT ) {
            changeHeight(-jumpValue);
        }
    }
}
