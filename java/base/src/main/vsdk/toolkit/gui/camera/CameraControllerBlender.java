package vsdk.toolkit.gui.camera;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

/**
Moves the camera with the numeric keypad, in the style of Blender.

Keys: 4 and 6 turn the camera, and its position, 5 degrees around the z
axis, 2 and 8 around its left axis; with Ctrl they move it instead along
its left axis (4 and 6) or its up axis (2 and 8). + and - move it along its
front axis, 1 resets its rotation and 5 switches between the perspective
and the orthogonal projections. The moves are of `STEP` units (the delta
movement is not used), and after a key the orthogonal zoom follows the
distance from the camera to the origin. The mouse does not change it.
*/
public class CameraControllerBlender extends CameraController {
    /** Distance that the keys move the camera */
    private static final double STEP = 100.0;

    /// BORROW: controlled camera, of the caller; must outlive this controller.
    private Camera cameraRef;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner).
    public CameraControllerBlender(Camera cameraRef)
    {
        this.cameraRef = cameraRef;
    }

    /**
    Turns the camera, and its position around the origin, by the angle
    (radians) around the axis.
    */
    private void turnAroundOrigin(double angle, Vector3Dd rotationAxis)
    {
        Matrix4x4d turn = new Matrix4x4d().axisRotation(angle, rotationAxis);
        setPose(cameraRef, turn.multiply(cameraRef.getPosition()),
            cameraRef.getFocusedPosition(), turn.multiply(cameraRef.getRotation()));
    }

    /**
    Moves the camera, and its focused position, by the given vector.
    */
    private void move(Vector3Dd translation)
    {
        setPose(cameraRef, cameraRef.getPosition().add(translation),
            cameraRef.getFocusedPosition().add(translation), cameraRef.getRotation());
    }

    /**
    Turns the camera by the angle around the axis, or with Ctrl moves it by
    `STEP` along the direction.
    */
    private void turnOrMove(boolean control, double angle,
        Vector3Dd rotationAxis, Vector3Dd direction)
    {
        if ( control ) {
            move(direction.multiply(STEP));
        }
        else {
            turnAroundOrigin(angle, rotationAxis);
        }
    }

    @Override
    public boolean processKeyPressedEvent(KeyEvent keyEvent)
    {
        Matrix4x4d R = cameraRef.getRotation();
        Vector3Dd front = axis(R, 0);
        Vector3Dd left = axis(R, 1);
        Vector3Dd up = axis(R, 2);
        Vector3Dd zAxis = new Vector3Dd(0, 0, 1);
        double angle = Math.toRadians(5);
        boolean control = (keyEvent.getModifierMask() & KeyEvent.MASK_CTRL) != 0;

        switch ( keyEvent.getKeycode() ) {
          case KeyEvent.KEY_NUM5:
            cameraRef.setProjectionMode(otherProjectionMode(cameraRef.getProjectionMode()));
            break;
          case KeyEvent.KEY_NUM4:
            turnOrMove(control, -angle, zAxis, left);
            break;
          case KeyEvent.KEY_NUM6:
            turnOrMove(control, angle, zAxis, left.multiply(-1));
            break;
          case KeyEvent.KEY_NUM2:
            turnOrMove(control, -angle, left, up.multiply(-1));
            break;
          case KeyEvent.KEY_NUM8:
            turnOrMove(control, angle, left, up);
            break;
          case KeyEvent.KEY_NUM1:
            setPose(cameraRef, cameraRef.getPosition(), cameraRef.getFocusedPosition(),
                new Matrix4x4d());
            break;
          case KeyEvent.KEY_NUMPLUS:
            move(front.multiply(STEP));
            break;
          case KeyEvent.KEY_NUMMINUS:
            move(front.multiply(-STEP));
            break;
          default:
            return false;
        }

        // Heuristic to simulate Blender's orthogonal behavior
        double distance = cameraRef.getPosition().length();
        if ( distance < 0.1 ) {
            cameraRef.setOrthogonalZoom(10);
        }
        else {
            cameraRef.setOrthogonalZoom(1 / distance);
        }
        return true;
    }

    @Override
    public boolean processKeyReleasedEvent(KeyEvent keyEvent)
    {
        return false;
    }

    @Override
    public boolean processMousePressedEvent(MouseEvent e)
    {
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
        return false;
    }

    @Override
    public boolean processMouseWheelEvent(MouseEvent e)
    {
        return false;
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

    /**
    The keys move the camera by `STEP`: the delta movement is not used.
    */
    @Override
    public void setDeltaMovement(double factor)
    {
    }
}
