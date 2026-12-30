import { Math as JavaMath } from "../../../java/lang/Math.js";
import { ColorRgb } from "../common/color/ColorRgb.js";
import { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../environment/camera/Camera.js";
import type { GizmoPrimitiveSink } from "./gizmo/GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.CameraVolumePainter`.

Presentation of the viewing volume of a `Camera`, shared by every adapter
that draws it, as segments in the space of the camera (its origin at the
position of the camera, looking along +x), to be transformed by its rotation
and position:

- The origin: three short segments along the axes, `ORIGIN_LINE_WIDTH`
  pixels wide, in `ORIGIN_COLOR`.
- The volume, `FRUSTUM_LINE_WIDTH` pixels wide, in `FRUSTUM_COLOR`: the
  frames of the near and far planes, each with a cross at its center and an
  arrow pointing up, and the four edges that join them.
*/
export class CameraVolumePainter {
    public static readonly ORIGIN_COLOR = new ColorRgb(1.0, 0.5, 0.5);
    public static readonly FRUSTUM_COLOR = new ColorRgb(0.0, 1.0, 1.0);
    public static readonly ORIGIN_LINE_WIDTH = 1.0;
    public static readonly FRUSTUM_LINE_WIDTH = 2.0;
    /// Length of the segments of the origin
    public static readonly ORIGIN_SIZE = 0.1;

    private constructor() {}

    /**
    Adds the segments of the origin and then the ones of the volume.
    @param outRef sink receiving the segments
    @param camRef the camera
    */
    /// BORROW: `outRef`, `camRef`: valid during the call
    public static paint(outRef: GizmoPrimitiveSink | null, camRef: Camera | null): void {
        if (outRef === null || camRef === null) {
            return;
        }
        const P = CameraVolumePainter;
        const npd = camRef.getNearPlaneDistance();
        const fpd = camRef.getFarPlaneDistance();
        let xn: number;
        let yn: number;

        if (camRef.getProjectionMode() !== Camera.PROJECTION_MODE_ORTHOGONAL) {
            yn = 2 * npd * Math.tan(JavaMath.toRadians(camRef.getFov()) / 2);
            xn = yn * (camRef.getViewportXSize() / camRef.getViewportYSize());
        } else if (camRef.getViewportXSize() > camRef.getViewportYSize()) {
            xn = 1;
            yn = camRef.getViewportYSize() / camRef.getViewportXSize();
        } else {
            xn = camRef.getViewportXSize() / camRef.getViewportYSize();
            yn = 1;
        }

        let xf = xn;
        let yf = yn;
        if (camRef.getProjectionMode() !== Camera.PROJECTION_MODE_ORTHOGONAL) {
            yf = 2 * fpd * Math.tan(JavaMath.toRadians(camRef.getFov()) / 2);
            xf = yf * (camRef.getViewportXSize() / camRef.getViewportYSize());
        }

        const delta = P.ORIGIN_SIZE;
        let w = P.ORIGIN_LINE_WIDTH;
        P.addLine(outRef, 0, 0, 0, delta, 0, 0, P.ORIGIN_COLOR, w);
        P.addLine(outRef, 0, -delta, 0, 0, delta, 0, P.ORIGIN_COLOR, w);
        P.addLine(outRef, 0, 0, -delta, 0, 0, delta, P.ORIGIN_COLOR, w);

        P.addPlane(outRef, npd, xn, yn);
        P.addPlane(outRef, fpd, xf, yf);

        w = P.FRUSTUM_LINE_WIDTH;
        P.addLine(outRef, npd, -xn / 2, -yn / 2, fpd, -xf / 2, -yf / 2, P.FRUSTUM_COLOR, w);
        P.addLine(outRef, npd, xn / 2, -yn / 2, fpd, xf / 2, -yf / 2, P.FRUSTUM_COLOR, w);
        P.addLine(outRef, npd, xn / 2, yn / 2, fpd, xf / 2, yf / 2, P.FRUSTUM_COLOR, w);
        P.addLine(outRef, npd, -xn / 2, yn / 2, fpd, -xf / 2, yf / 2, P.FRUSTUM_COLOR, w);
    }

    /**
    Adds the frame of a plane of the volume, with the cross at its center
    and the arrow pointing up.
    */
    /// BORROW: `outRef`: valid during the call
    private static addPlane(outRef: GizmoPrimitiveSink, x: number, w: number, h: number): void {
        const P = CameraVolumePainter;
        const lw = P.FRUSTUM_LINE_WIDTH;
        const c = P.FRUSTUM_COLOR;

        P.addLine(outRef, x, -w / 2, -h / 2, x, w / 2, -h / 2, c, lw);
        P.addLine(outRef, x, w / 2, -h / 2, x, w / 2, h / 2, c, lw);
        P.addLine(outRef, x, w / 2, h / 2, x, -w / 2, h / 2, c, lw);
        P.addLine(outRef, x, -w / 2, h / 2, x, -w / 2, -h / 2, c, lw);
        P.addLine(outRef, x, -w / 10, -h / 10, x, w / 10, h / 10, c, lw);
        P.addLine(outRef, x, w / 10, -h / 10, x, -w / 10, h / 10, c, lw);
        P.addLine(outRef, x, -w / 10, h / 2, x, 0, h / 2 + h / 10, c, lw);
        P.addLine(outRef, x, 0, h / 2 + h / 10, x, w / 10, h / 2, c, lw);
    }

    /// BORROW: `outRef`: valid during the call
    private static addLine(
        outRef: GizmoPrimitiveSink,
        x1: number,
        y1: number,
        z1: number,
        x2: number,
        y2: number,
        z2: number,
        color: ColorRgb,
        lineWidth: number,
    ): void {
        outRef.addSegment(new Vector3Dd(x1, y1, z1), new Vector3Dd(x2, y2, z2), color, lineWidth, 0.0);
    }
}
