import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import type { Light } from "../../environment/light/Light.js";
import { LightGizmoOmniBillboard } from "../../gui/gizmo/LightGizmoOmniBillboard.js";
import { LightGizmoStyle } from "../../gui/gizmo/LightGizmoStyle.js";
import type { GizmoPrimitiveSink } from "./GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.gizmo.LightGizmo3DPainter`.

Presentation of the gizmo of a light, shared by every adapter that draws it,
as segments in world coordinates, of the emission color of the light (or
`SELECTED_COLOR`, wider, when it is selected), with a constant apparent size
in the viewport (see `LightGizmoOmniBillboard.calculateWorldHalfSize`):

- `LightGizmoStyle.CROSS`: three segments along the axes, centered at the
  light.
- `LightGizmoStyle.OMNI_BILLBOARD`: the pattern of
  `LightGizmoOmniBillboard.createLinePattern`, centered at the light and
  facing the camera; without a camera, the cross.
*/
export class LightGizmo3DPainter {
    public static readonly SELECTED_COLOR = new ColorRgb(1, 1, 0);
    public static readonly LINE_WIDTH = 2.0;
    public static readonly SELECTED_LINE_WIDTH = 4.0;

    private constructor() {}

    /**
    @param outRef sink receiving the segments
    @param lightRef the light
    @param cameraRef camera that views the light, or null
    @param style shape of the gizmo
    @param selected true if the light is selected
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param scale factor applied to the size of the gizmo
    */
    /// BORROW: `outRef`, `lightRef`, `cameraRef`: valid during the call
    public static paint(
        outRef: GizmoPrimitiveSink | null,
        lightRef: Light | null,
        cameraRef: Camera | null,
        style: LightGizmoStyle,
        selected: boolean,
        viewportWidth: number,
        viewportHeight: number,
        scale: number,
    ): void {
        if (outRef === null || lightRef === null) {
            return;
        }
        const P = LightGizmo3DPainter;
        const p = lightRef.getPosition();
        const c = selected ? P.SELECTED_COLOR : lightRef.getEmission();
        const w = selected ? P.SELECTED_LINE_WIDTH : P.LINE_WIDTH;
        const halfSize =
            LightGizmoOmniBillboard.calculateWorldHalfSize(cameraRef, p, viewportWidth, viewportHeight) * scale;

        if (style === LightGizmoStyle.OMNI_BILLBOARD && cameraRef !== null) {
            P.paintBillboard(outRef, p, cameraRef, 2.0 * halfSize, c, w);
            return;
        }
        P.paintCross(outRef, p, halfSize, c, w);
    }

    /**
    Adds the cross of a light: three segments along x, y and z (in this
    order), centered at p, of half size d.
    @param outRef sink receiving the segments
    @param p center of the cross
    @param d half size of the cross
    @param c color of the segments
    @param w width of the segments
    */
    /// BORROW: `outRef`: valid during the call
    public static paintCross(outRef: GizmoPrimitiveSink, p: Vector3Dd, d: number, c: ColorRgb, w: number): void {
        outRef.addSegment(new Vector3Dd(p.x() - d, p.y(), p.z()), new Vector3Dd(p.x() + d, p.y(), p.z()), c, w, 0.0);
        outRef.addSegment(new Vector3Dd(p.x(), p.y() - d, p.z()), new Vector3Dd(p.x(), p.y() + d, p.z()), c, w, 0.0);
        outRef.addSegment(new Vector3Dd(p.x(), p.y(), p.z() - d), new Vector3Dd(p.x(), p.y(), p.z() + d), c, w, 0.0);
    }

    /// BORROW: `outRef`, `cameraRef`: valid during the call
    private static paintBillboard(
        outRef: GizmoPrimitiveSink,
        center: Vector3Dd,
        cameraRef: Camera,
        worldSize: number,
        c: ColorRgb,
        w: number,
    ): void {
        const right = cameraRef.getLeft().multiply(-1.0).normalized();
        const up = cameraRef.getUp().normalized();
        const pattern = LightGizmoOmniBillboard.createLinePattern();
        const map = LightGizmo3DPainter.mapPatternPointToWorld;

        for (let i = 0; i < pattern.getNumLines(); i++) {
            const line = pattern.get2DLine(i);

            outRef.addSegment(
                map(line[0], center, right, up, worldSize),
                map(line[1], center, right, up, worldSize),
                c,
                w,
                0.0,
            );
        }
    }

    /**
    @return the point of the pattern (in [0, 1] x [0, 1], centered at
    (0.5, 0.5)) on the plane through the center spanned by right and up
    */
    private static mapPatternPointToWorld(
        point: Vector3Dd,
        center: Vector3Dd,
        right: Vector3Dd,
        up: Vector3Dd,
        worldSize: number,
    ): Vector3Dd {
        const localX = (point.x() - 0.5) * worldSize;
        const localY = (point.y() - 0.5) * worldSize;

        return center.add(right.multiply(localX)).add(up.multiply(localY));
    }
}
