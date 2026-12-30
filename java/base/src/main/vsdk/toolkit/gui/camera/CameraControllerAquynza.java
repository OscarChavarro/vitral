package vsdk.toolkit.gui.camera;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

/**
Flies the camera from its own point of view.

Keys: the arrows turn it (yaw and pitch, by an angle that depends on the
field of view), S and s roll it 5 degrees, x/X, y/Y and z/Z move it by the
delta movement along the axes, the view volume keys of `CameraController`
(A/a, N/n, F/f and p) change its view volume, and i prints it.

Mouse: dragging with button 1 turns it, with button 2 moves it sideways
and up or down, and with button 3 advances and rolls it; the wheel widens
or narrows its view volume.
*/
public class CameraControllerAquynza extends CameraController {

    /// BORROW: controlled camera, of the caller; must outlive this controller.
    private Camera cameraRef;
    private int oldMouseX;
    private int oldMouseY;
    private double deltaMovement;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner).
    public CameraControllerAquynza(Camera cameraRef)
    {
        this.cameraRef = cameraRef;
        oldMouseX = 0;
        oldMouseY = 0;
        deltaMovement = 0.25;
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

    /**
    Turns the camera, in place, by the given changes of its Euler angles.
    */
    private void turn(double yawChange, double pitchChange, double rollChange)
    {
        setPose(cameraRef, cameraRef.getPosition(), cameraRef.getFocusedPosition(),
            turned(cameraRef.getRotation(), yawChange, pitchChange, rollChange));
    }

    @Override
    public boolean processKeyPressedEvent(KeyEvent keyEvent)
    {
        double angleStep = angleStepForFov(cameraRef.getFov());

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
            translate(cameraRef, -deltaMovement, 0, 0);
            return true;
          case KeyEvent.KEY_X:
            translate(cameraRef, deltaMovement, 0, 0);
            return true;
          case KeyEvent.KEY_y:
            translate(cameraRef, 0, -deltaMovement, 0);
            return true;
          case KeyEvent.KEY_Y:
            translate(cameraRef, 0, deltaMovement, 0);
            return true;
          case KeyEvent.KEY_z:
            translate(cameraRef, 0, 0, -deltaMovement);
            return true;
          case KeyEvent.KEY_Z:
            translate(cameraRef, 0, 0, deltaMovement);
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

    /**
    Turns the camera around its up axis by -0.01 radians per unit of the
    horizontal change of the mouse, after turning it around its left axis
    by 0.01 radians per unit of the vertical change.
    */
    private void turnWithDrag(int deltaX, int deltaY)
    {
        Matrix4x4d R = cameraRef.getRotation();
        Vector3Dd left = axis(R, 1);
        Vector3Dd up = axis(R, 2);

        R = new Matrix4x4d().axisRotation(0.01 * deltaY,
            left.x(), left.y(), left.z()).multiply(R);
        R = new Matrix4x4d().axisRotation(-0.01 * deltaX,
            up.x(), up.y(), up.z()).multiply(R);
        setPose(cameraRef, cameraRef.getPosition(), cameraRef.getFocusedPosition(), R);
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
            turnWithDrag(deltaX, deltaY);
            return true;
        }
        if ( (modifiers & MouseEvent.BUTTON2_DOWN_MASK) != 0 ) {
            moveWithDrag(cameraRef, deltaX, deltaY, deltaMovement / 5);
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
