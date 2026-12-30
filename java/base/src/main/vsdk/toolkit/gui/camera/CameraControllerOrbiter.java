package vsdk.toolkit.gui.camera;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

/**
Orbits the camera around a point of interest.

Keys: the arrows orbit it (by an angle that depends on the field of view),
S and s roll it 5 degrees, x/X, y/Y and z/Z move it by the delta movement
along the axes (and the point of interest to its focused position), the
view volume keys of `CameraController` (A/a, N/n, F/f and p) change its
view volume, and i prints it.

Mouse: dragging with button 1 orbits it, with button 2 moves it sideways
and up or down (and the point of interest to its focused position), and
with button 3 advances and rolls it; the wheel widens or narrows its view
volume.
*/
public class CameraControllerOrbiter extends CameraController {

    /// BORROW: controlled camera, of the caller; must outlive this controller.
    private Camera cameraRef;
    private int oldMouseX;
    private int oldMouseY;
    private double deltaMovement;
    private Vector3Dd pointOfInterest;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner).
    public CameraControllerOrbiter(Camera cameraRef)
    {
        this.cameraRef = cameraRef;
        oldMouseX = 0;
        oldMouseY = 0;
        deltaMovement = 0.25;
        pointOfInterest = new Vector3Dd(0, 0, 0);
    }

    public double getDeltaMovement()
    {
        return deltaMovement;
    }

    @Override
    public void setDeltaMovement(double val)
    {
        deltaMovement = val;
    }

    public Vector3Dd getPointOfInterest()
    {
        return new Vector3Dd(pointOfInterest);
    }

    /**
    @param pointOfInterest the point to orbit around; null means the origin
    */
    public void setPointOfInterest(Vector3Dd pointOfInterest)
    {
        if ( pointOfInterest == null ) {
            this.pointOfInterest = new Vector3Dd(0, 0, 0);
            return;
        }
        this.pointOfInterest = Vector3Dd.copyOf(pointOfInterest);
    }

    /**
    Turns the camera position around the point of interest: by the pitch
    change around its left axis, then by the yaw change around its up axis,
    and makes it look at the point.
    @return false, changing nothing, when the camera is at the point of
    interest or would look along its up axis
    */
    private boolean orbitAroundPointOfInterest(double yawDelta, double pitchDelta)
    {
        Vector3Dd eyePosition = cameraRef.getPosition();
        Vector3Dd offset = eyePosition.subtract(pointOfInterest);

        if ( offset.length() < 1e-9 ) {
            return false;
        }

        Matrix4x4d R = cameraRef.getRotation();
        Vector3Dd axisLeft = axis(R, 1).normalized();
        Vector3Dd axisUp = axis(R, 2).normalized();

        if ( Math.abs(pitchDelta) > 0 ) {
            offset = new Matrix4x4d().axisRotation(pitchDelta,
                axisLeft.x(), axisLeft.y(), axisLeft.z()).multiply(offset);
        }
        if ( Math.abs(yawDelta) > 0 ) {
            offset = new Matrix4x4d().axisRotation(yawDelta,
                axisUp.x(), axisUp.y(), axisUp.z()).multiply(offset);
        }

        Vector3Dd newEyePosition = pointOfInterest.add(offset);
        Vector3Dd newFrontDirection =
            pointOfInterest.subtract(newEyePosition).normalized();
        if ( Math.abs(newFrontDirection.dotProduct(cameraRef.getUp())) > 0.99999 ) {
            return false;
        }

        cameraRef.setPosition(newEyePosition);
        cameraRef.setFocusedPositionMaintainingOrthogonality(pointOfInterest);
        return true;
    }

    /**
    Moves the camera by the given distances along the axes, and the point
    of interest to its new focused position.
    */
    private void translateWithPointOfInterest(double dx, double dy, double dz)
    {
        pointOfInterest = translate(cameraRef, dx, dy, dz);
    }

    @Override
    public boolean processKeyPressedEvent(KeyEvent keyEvent)
    {
        double angleStep = angleStepForFov(cameraRef.getFov());

        switch ( keyEvent.getKeycode() ) {
          case KeyEvent.KEY_UP:
            return orbitAroundPointOfInterest(0, -angleStep);
          case KeyEvent.KEY_DOWN:
            return orbitAroundPointOfInterest(0, angleStep);
          case KeyEvent.KEY_LEFT:
            return orbitAroundPointOfInterest(angleStep, 0);
          case KeyEvent.KEY_RIGHT:
            return orbitAroundPointOfInterest(-angleStep, 0);
          case KeyEvent.KEY_S:
            setPose(cameraRef, cameraRef.getPosition(), cameraRef.getFocusedPosition(),
                turned(cameraRef.getRotation(), 0, 0, -Math.toRadians(5)));
            return true;
          case KeyEvent.KEY_s:
            setPose(cameraRef, cameraRef.getPosition(), cameraRef.getFocusedPosition(),
                turned(cameraRef.getRotation(), 0, 0, Math.toRadians(5)));
            return true;

          case KeyEvent.KEY_x:
            translateWithPointOfInterest(-deltaMovement, 0, 0);
            return true;
          case KeyEvent.KEY_X:
            translateWithPointOfInterest(deltaMovement, 0, 0);
            return true;
          case KeyEvent.KEY_y:
            translateWithPointOfInterest(0, -deltaMovement, 0);
            return true;
          case KeyEvent.KEY_Y:
            translateWithPointOfInterest(0, deltaMovement, 0);
            return true;
          case KeyEvent.KEY_z:
            translateWithPointOfInterest(0, 0, -deltaMovement);
            return true;
          case KeyEvent.KEY_Z:
            translateWithPointOfInterest(0, 0, deltaMovement);
            return true;

          case KeyEvent.KEY_i:
            System.out.println(cameraRef);
            return false;

          default:
            return changeViewVolumeWithKey(cameraRef, keyEvent.getKeycode());
        }
    }

    @Override
    public boolean processKeyReleasedEvent(KeyEvent keyEvent)
    {
        return false;
    }

    @Override
    public boolean processMousePressedEvent(MouseEvent e)
    {
        oldMouseX = e.getX();
        oldMouseY = e.getY();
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

    @Override
    public boolean processMouseDraggedEvent(MouseEvent e)
    {
        int deltaX = clampDragDelta(e.getX() - oldMouseX);
        int deltaY = clampDragDelta(e.getY() - oldMouseY);
        int modifiers = e.getModifiers();

        oldMouseX = e.getX();
        oldMouseY = e.getY();

        if ( (modifiers & MouseEvent.BUTTON1_DOWN_MASK) != 0 ) {
            return orbitAroundPointOfInterest(-0.01 * deltaX, 0.01 * deltaY);
        }
        if ( (modifiers & MouseEvent.BUTTON2_DOWN_MASK) != 0 ) {
            pointOfInterest = moveWithDrag(cameraRef, deltaX, deltaY, deltaMovement / 5);
            return true;
        }
        if ( (modifiers & MouseEvent.BUTTON3_DOWN_MASK) != 0 ) {
            advanceWithDrag(cameraRef, deltaX, deltaY, deltaMovement / 5);
            return true;
        }
        return false;
    }

    @Override
    public boolean processMouseWheelEvent(MouseEvent e)
    {
        changeViewVolume(cameraRef, e.getClicks());
        return e.getClicks() != 0;
    }

    /// BORROW (return): controlled camera, of the program that gave it to the controller.
    @Override
    public Camera getCamera()
    {
        return cameraRef;
    }

    /// BORROW: `cameraRef`: camera of the caller, kept by the controller; must outlive it or be
    /// replaced before.
    @Override
    public void setCamera(Camera cameraRef)
    {
        this.cameraRef = cameraRef;
    }
}
