package vsdk.toolkit.gui.camera;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.Controller;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

/**
A `CameraController` changes a `Camera` from the keyboard and the mouse.
Besides the interface of the controllers, this class gives them the
operations they share: the steps of the view volume (field of view,
orthogonal zoom, near and far planes) and the moves of the camera.

The rotation matrix of a camera has its front, left and up axes as
columns 0, 1 and 2.
*/
public abstract class CameraController extends Controller {
    /** Tolerance of the comparisons with the limits of the view volume */
    protected static final double EPSILON = 0.0001;

    /** Largest change of a mouse coordinate that a drag event applies */
    protected static final int MAXIMUM_DRAG_DELTA = 5;

    public abstract boolean processKeyPressedEvent(KeyEvent keyEvent);

    public abstract boolean processKeyReleasedEvent(KeyEvent keyEvent);

    public abstract boolean processMousePressedEvent(MouseEvent e);

    public abstract boolean processMouseReleasedEvent(MouseEvent e);

    public abstract boolean processMouseClickedEvent(MouseEvent e);

    public abstract boolean processMouseMovedEvent(MouseEvent e);

    public abstract boolean processMouseDraggedEvent(MouseEvent e);

    public abstract boolean processMouseWheelEvent(MouseEvent e);

    /// BORROW (return): controlled camera, of the program that gave it to the controller.
    public abstract Camera getCamera();
    /// BORROW: `cameraRef`: camera of the caller, kept by the controller; must outlive it or be
    /// replaced before.
    public abstract void setCamera(Camera cameraRef);
    public abstract void setDeltaMovement(double factor);

    public void tick(double inCurrentTime)
    {
    }

    /**
    @return the angle, in radians, that an arrow key turns the camera: the
    narrower the field of view (in degrees), the smaller the angle
    */
    protected static double angleStepForFov(double fov)
    {
        if ( fov > 90 ) return Math.toRadians(10);
        if ( fov > 45 ) return Math.toRadians(5);
        if ( fov > 15 ) return Math.toRadians(2.5);
        if ( fov > 5 ) return Math.toRadians(1);
        return Math.toRadians(0.1);
    }

    /**
    @return the distance one step farther: the step is a tenth of the order
    of magnitude of the distance, it doubles from one million on, and the
    result stops at ten million
    */
    protected static double augmentLogarithmic(double val)
    {
        if ( val < 0.001 ) return val + 0.0001;
        if ( val < 0.01 ) return val + 0.001;
        if ( val < 0.1 - EPSILON ) return val + 0.01;
        if ( val < 1 - EPSILON ) return val + 0.1;
        if ( val < 10 - EPSILON ) return val + 1;
        if ( val < 100 - EPSILON ) return val + 10;
        if ( val < 1000 - EPSILON ) return val + 100;
        if ( val < 10000 - EPSILON ) return val + 1000;
        if ( val < 100000 - EPSILON ) return val + 10000;
        if ( val < 1000000 - EPSILON ) return val + 100000;
        if ( val < 10000000 - EPSILON ) return val * 2;
        return 10000000;
    }

    /**
    @return the distance one step closer, undoing `augmentLogarithmic`: it
    halves over ten million, and the result stops at 0.0001
    */
    protected static double diminishLogarithmic(double val)
    {
        if ( val > 10000000 + EPSILON ) return val / 2;
        if ( val > 1000000 + EPSILON ) return val - 1000000;
        if ( val > 100000 + EPSILON ) return val - 100000;
        if ( val > 10000 + EPSILON ) return val - 10000;
        if ( val > 1000 + EPSILON ) return val - 1000;
        if ( val > 100 + EPSILON ) return val - 100;
        if ( val > 10 + EPSILON ) return val - 10;
        if ( val > 1 + EPSILON ) return val - 1;
        if ( val > 0.1 + EPSILON ) return val - 0.1;
        if ( val > 0.01 + EPSILON ) return val - 0.01;
        if ( val > 0.001 + EPSILON ) return val - 0.001;
        if ( val > 0.0001 + EPSILON ) return val - 0.0001;
        return 0.0001;
    }

    /**
    @return the field of view, in degrees, widened by the given number of
    steps: steps of 0.1 degrees under 0.1, of 1 degree under 1 and of 5
    degrees under 175 (a wider field of view stays)
    */
    protected static double widenFov(double fov, int steps)
    {
        if ( fov < 0.1 - EPSILON ) return fov + 0.1 * steps;
        if ( fov < 1 - EPSILON ) return fov + steps;
        if ( fov < 175 - EPSILON ) return fov + 5 * steps;
        return fov;
    }

    /**
    @return the field of view, in degrees, narrowed by the given number of
    steps: steps of 5 degrees over 5, of 1 degree over 1 and of 0.1 degrees
    over 0.1 (a narrower field of view stays)
    */
    protected static double narrowFov(double fov, int steps)
    {
        if ( fov > 5 + EPSILON ) return fov - 5 * steps;
        if ( fov > 1 + EPSILON ) return fov - steps;
        if ( fov > 0.1 + EPSILON ) return fov - 0.1 * steps;
        return fov;
    }

    /**
    Widens (for positive clicks) or narrows (for negative clicks) the view
    volume of the camera: a perspective camera changes its field of view,
    an orthogonal one divides (or multiplies) its zoom by twice the clicks.
    */
    /// BORROW: `cameraRef`: valid during the call.
    protected static void changeViewVolume(Camera cameraRef, int clicks)
    {
        boolean orthogonal =
            cameraRef.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL;
        if ( clicks > 0 ) {
            if ( orthogonal ) {
                cameraRef.setOrthogonalZoom(cameraRef.getOrthogonalZoom() / (2 * clicks));
            }
            else {
                cameraRef.setFov(widenFov(cameraRef.getFov(), clicks));
            }
        }
        else if ( clicks < 0 ) {
            if ( orthogonal ) {
                cameraRef.setOrthogonalZoom(cameraRef.getOrthogonalZoom() * (-2 * clicks));
            }
            else {
                cameraRef.setFov(narrowFov(cameraRef.getFov(), -clicks));
            }
        }
    }

    /**
    Changes the view volume of the camera with the keys A and a (as one
    click of the wheel forward and backward), N and n (the near plane one
    step farther and closer), F and f (the same for the far plane) and p
    (switches between the perspective and the orthogonal projections).
    @return true for those keys; false, changing nothing, for the others
    */
    /// BORROW: `cameraRef`: valid during the call.
    protected static boolean changeViewVolumeWithKey(Camera cameraRef, int keycode)
    {
        switch ( keycode ) {
          case KeyEvent.KEY_A:
            changeViewVolume(cameraRef, 1);
            return true;
          case KeyEvent.KEY_a:
            changeViewVolume(cameraRef, -1);
            return true;
          case KeyEvent.KEY_N:
            cameraRef.setNearPlaneDistance(augmentLogarithmic(cameraRef.getNearPlaneDistance()));
            return true;
          case KeyEvent.KEY_n:
            cameraRef.setNearPlaneDistance(diminishLogarithmic(cameraRef.getNearPlaneDistance()));
            return true;
          case KeyEvent.KEY_F:
            cameraRef.setFarPlaneDistance(augmentLogarithmic(cameraRef.getFarPlaneDistance()));
            return true;
          case KeyEvent.KEY_f:
            cameraRef.setFarPlaneDistance(diminishLogarithmic(cameraRef.getFarPlaneDistance()));
            return true;
          case KeyEvent.KEY_p:
            cameraRef.setProjectionMode(otherProjectionMode(cameraRef.getProjectionMode()));
            return true;
          default:
            return false;
        }
    }

    /**
    @return orthogonal for a perspective projection, perspective otherwise
    */
    protected static int otherProjectionMode(int projectionMode)
    {
        if ( projectionMode == Camera.PROJECTION_MODE_PERSPECTIVE ) {
            return Camera.PROJECTION_MODE_ORTHOGONAL;
        }
        return Camera.PROJECTION_MODE_PERSPECTIVE;
    }

    /**
    @return the rotation with its Euler angles changed by the given angles
    (radians); the pitch stays between -90 and 90 degrees
    */
    protected static Matrix4x4d turned(Matrix4x4d R,
        double yawChange, double pitchChange, double rollChange)
    {
        double yaw = R.obtainEulerYawAngle() + yawChange;
        double pitch = R.obtainEulerPitchAngle() + pitchChange;
        double roll = R.obtainEulerRollAngle() + rollChange;

        if ( pitch < Math.toRadians(-90) ) {
            pitch = Math.toRadians(-90);
        }
        if ( pitch > Math.toRadians(90) ) {
            pitch = Math.toRadians(90);
        }
        return R.eulerAnglesRotation(yaw, pitch, roll);
    }

    /**
    @return the axis of the rotation in the given column: 0 for front, 1
    for left and 2 for up
    */
    protected static Vector3Dd axis(Matrix4x4d R, int column)
    {
        return new Vector3Dd(R.get(0, column), R.get(1, column), R.get(2, column));
    }

    /**
    Places the camera at the eye position, at the distance of the focused
    position, and with the rotation (which gives its direction).
    */
    /// BORROW: `cameraRef`: valid during the call.
    protected static void setPose(Camera cameraRef, Vector3Dd eyePosition,
        Vector3Dd focusedPosition, Matrix4x4d R)
    {
        cameraRef.setPosition(eyePosition);
        cameraRef.setFocusedPositionMaintainingOrthogonality(focusedPosition);
        cameraRef.setRotation(R);
    }

    /**
    Moves the camera, and its focused position, by the given distances
    along the axes.
    @return the new focused position
    */
    /// BORROW: `cameraRef`: valid during the call.
    protected static Vector3Dd translate(Camera cameraRef,
        double dx, double dy, double dz)
    {
        Vector3Dd eyePosition = cameraRef.getPosition();
        Vector3Dd focusedPosition = cameraRef.getFocusedPosition();
        eyePosition = new Vector3Dd(eyePosition.x() + dx,
            eyePosition.y() + dy, eyePosition.z() + dz);
        focusedPosition = new Vector3Dd(focusedPosition.x() + dx,
            focusedPosition.y() + dy, focusedPosition.z() + dz);
        setPose(cameraRef, eyePosition, focusedPosition, cameraRef.getRotation());
        return focusedPosition;
    }

    /**
    @return the change of a mouse coordinate, limited to
    `MAXIMUM_DRAG_DELTA` in each direction
    */
    protected static int clampDragDelta(int delta)
    {
        if ( delta > MAXIMUM_DRAG_DELTA ) return MAXIMUM_DRAG_DELTA;
        if ( delta < -MAXIMUM_DRAG_DELTA ) return -MAXIMUM_DRAG_DELTA;
        return delta;
    }

    /**
    Moves the camera, and its focused position, against its left axis by
    `step` times the horizontal change of the mouse, and against its up
    axis by `step` times the vertical one.
    @return the new focused position
    */
    /// BORROW: `cameraRef`: valid during the call.
    protected static Vector3Dd moveWithDrag(Camera cameraRef,
        int deltaX, int deltaY, double step)
    {
        Matrix4x4d R = cameraRef.getRotation();
        Vector3Dd left = axis(R, 1);
        Vector3Dd up = axis(R, 2);
        Vector3Dd eyePosition = cameraRef.getPosition()
            .subtract(left.multiply(step * deltaX))
            .subtract(up.multiply(step * deltaY));
        Vector3Dd focusedPosition = cameraRef.getFocusedPosition()
            .subtract(left.multiply(step * deltaX))
            .subtract(up.multiply(step * deltaY));
        setPose(cameraRef, eyePosition, focusedPosition, R);
        return focusedPosition;
    }

    /**
    Moves the camera back along its front axis by `step` times the vertical
    change of the mouse (forward when the mouse goes up), and rolls it
    around that axis by 0.01 radians per unit of the horizontal change.
    */
    /// BORROW: `cameraRef`: valid during the call.
    protected static void advanceWithDrag(Camera cameraRef,
        int deltaX, int deltaY, double step)
    {
        Matrix4x4d R = cameraRef.getRotation();
        Vector3Dd front = axis(R, 0);
        Vector3Dd eyePosition = cameraRef.getPosition()
            .subtract(front.multiply(step * deltaY));
        Matrix4x4d roll = new Matrix4x4d().axisRotation(0.01 * deltaX,
            front.x(), front.y(), front.z());
        setPose(cameraRef, eyePosition, cameraRef.getFocusedPosition(),
            roll.multiply(R));
    }
}
