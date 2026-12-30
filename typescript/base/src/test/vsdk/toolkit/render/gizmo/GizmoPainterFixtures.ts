// Port of java/base/src/test/vsdk/toolkit/render/gizmo/GizmoPainterFixtures.java
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { ViewportElementScaler } from "vsdk/toolkit/gui/viewport/ViewportElementScaler.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import type { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

/**
Cameras and scalers shared by the tests of the gizmo painters.
*/
export class GizmoPainterFixtures {
    private constructor() {}

    /**
    @return a perspective camera of a 400 x 400 viewport, looking at the
    origin from (5, -6, 4)
    */
    public static createCamera(): Camera {
        const camera = new Camera();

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
    public static createScaler(): ViewportElementScaler {
        const scaler = new ViewportElementScaler();

        scaler.setScreenResolution(640, 480);
        return scaler;
    }

    /**
    @return the number of primitives of a kind
    */
    public static count(list: Gizmo3DDrawList, kind: Gizmo3DDrawList.Kind, translucent: boolean): number {
        let n = 0;

        for (const p of list.getPrimitives()) {
            if (p.getKind() === kind && p.isTranslucent() === translucent) {
                n++;
            }
        }
        return n;
    }

    /**
    @return the number of labels of a list
    */
    public static countLabels(list: Gizmo2DDrawList): number {
        let n = 0;

        for (const p of list.getPrimitivesInDrawingOrder()) {
            if (p.getKind() === Gizmo2DDrawList.Kind.LABEL) {
                n++;
            }
        }
        return n;
    }
}
