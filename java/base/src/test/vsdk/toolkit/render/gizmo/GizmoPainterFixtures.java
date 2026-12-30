package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;

/**
Cameras and scalers shared by the tests of the gizmo painters.
*/
final class GizmoPainterFixtures
{
    private GizmoPainterFixtures()
    {
    }

    /**
    @return a perspective camera of a 400 x 400 viewport, looking at the
    origin from (5, -6, 4)
    */
    static Camera createCamera()
    {
        Camera camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 400);
        camera.setPosition(new Vector3Dd(5, -6, 4));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        return camera;
    }

    /**
    @return the scaler of a legacy resolution, where the sizes are the
    designed ones
    */
    static ViewportElementScaler createScaler()
    {
        ViewportElementScaler scaler = new ViewportElementScaler();

        scaler.setScreenResolution(640, 480);
        return scaler;
    }

    /**
    @return the number of primitives of a kind
    */
    static int count(Gizmo3DDrawList list, Gizmo3DDrawList.Kind kind,
                     boolean translucent)
    {
        int n = 0;

        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            if ( p.getKind() == kind && p.isTranslucent() == translucent ) {
                n++;
            }
        }
        return n;
    }

    /**
    @return the number of labels of a list
    */
    static int countLabels(Gizmo2DDrawList list)
    {
        int n = 0;

        for ( Gizmo2DDrawList.Primitive p : list.getPrimitivesInDrawingOrder() ) {
            if ( p.getKind() == Gizmo2DDrawList.Kind.LABEL ) {
                n++;
            }
        }
        return n;
    }
}
