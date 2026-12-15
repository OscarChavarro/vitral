import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import { CameraRaySampler } from "../../environment/camera/CameraRaySampler.js";
import type { DoomMapLineFrame } from "../../environment/geometry/doom/DoomMapLineFrame.js";
import type { DoomMapVertexColumn } from "../../environment/geometry/doom/DoomMapVertexColumn.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { Gizmo3DDrawList } from "../gizmo/Gizmo3DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomMapLinePainter`.

Presents lines of a map of the Doom engine, which are upright frames of its 3D model (DoomMapLineFrame): a yellow line
at each height, and one at each end of the frame, from the lowest height to the highest one. Seen from above a frame is
one yellow line.

Each line of a frame is a quadrilateral that faces the camera, so that it has a thickness, which is the same in pixels
at any distance: WIDTH, or EMPHASIZED_WIDTH for a line drawn alone, which also has the numbers of its two vertices in
yellow beyond its ends.

The backends that draw the lists are the `DoomMapLineRenderer`s of each adapter (`WebGLDoomMapLineRenderer`...).
*/
export class DoomMapLinePainter {
    /** The thickness of a line, in pixels */
    public static readonly WIDTH = 3.0;
    public static readonly EMPHASIZED_WIDTH = 6.0;
    public static readonly FONT_SIZE = 22;
    /** The distance from an end of the line to the number of its vertex, in pixels */
    public static readonly LABEL_GAP = 10.0;
    private static readonly YELLOW = new ColorRgb(1.0, 1.0, 0.0);

    private constructor() {}

    /**
    Adds the quadrilaterals of some frames, as one list of triangles.
    @param out list that receives the triangles, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param emphasized whether the lines are thicker, as a line alone is
    */
    public static paintFrames(
        out: Gizmo3DDrawList,
        frames: ArrayList<DoomMapLineFrame>,
        camera: Camera,
        emphasized: boolean,
    ): void {
        const view = new CameraRaySampler(camera);
        const near = camera.getNearPlaneDistance();
        const width = emphasized ? DoomMapLinePainter.EMPHASIZED_WIDTH : DoomMapLinePainter.WIDTH;
        const triangles = new ArrayList<Vector3Dd>();

        for (let i = 0; i < frames.size(); i++) {
            const start = frames.get(i).getStart();
            const end = frames.get(i).getEnd();
            for (let j = 0; j < frames.get(i).getHeightCount(); j++) {
                DoomMapLinePainter.addLine(
                    triangles,
                    DoomMapLinePainter.pointOf(start, start.getHeight(j)),
                    DoomMapLinePainter.pointOf(end, end.getHeight(j)),
                    view,
                    near,
                    width,
                );
            }
            DoomMapLinePainter.addLine(
                triangles,
                DoomMapLinePainter.pointOf(start, start.getLowest()),
                DoomMapLinePainter.pointOf(start, start.getHighest()),
                view,
                near,
                width,
            );
            DoomMapLinePainter.addLine(
                triangles,
                DoomMapLinePainter.pointOf(end, end.getLowest()),
                DoomMapLinePainter.pointOf(end, end.getHighest()),
                view,
                near,
                width,
            );
        }
        out.addTriangles(triangles.toArray(), DoomMapLinePainter.YELLOW, 1.0);
    }

    private static pointOf(column: DoomMapVertexColumn, height: number): Vector3Dd {
        return new Vector3Dd(column.getPosition().x(), column.getPosition().y(), height);
    }

    /**
    Adds the two triangles of the quadrilateral of a segment: its ends moved to both sides across the direction of the
    view. Its part behind the near plane of a perspective camera is left out, and a segment seen along its direction has
    no quadrilateral.
    */
    private static addLine(
        triangles: ArrayList<Vector3Dd>,
        start: Vector3Dd,
        end: Vector3Dd,
        view: CameraRaySampler,
        near: number,
        width: number,
    ): void {
        const orthogonal = view.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL;
        let startDepth = start.subtract(view.getEyePosition()).dotProduct(view.getFront());
        let endDepth = end.subtract(view.getEyePosition()).dotProduct(view.getFront());
        let from = start;
        let to = end;

        if (!orthogonal) {
            if (startDepth < near && endDepth < near) {
                return;
            }
            if (startDepth < near) {
                from = start.add(end.subtract(start).multiply((near - startDepth) / (endDepth - startDepth)));
                startDepth = near;
            } else if (endDepth < near) {
                to = start.add(end.subtract(start).multiply((near - startDepth) / (endDepth - startDepth)));
                endDepth = near;
            }
        }
        // The normal of the plane of the segment and the eye is across every point of the segment
        const along = to.subtract(from);
        const towards = orthogonal ? view.getFront() : from.subtract(view.getEyePosition());
        const normal = along.crossProduct(towards);
        if (normal.length() <= 1.0e-9 * along.length() * towards.length()) {
            return;
        }
        const halfWidth = ((width / 2.0) * view.getViewPlaneHeight()) / Math.max(1.0, view.getViewportYSize());
        const across = normal.normalized().multiply(halfWidth);
        const fromAcross = orthogonal ? across : across.multiply(startDepth);
        const toAcross = orthogonal ? across : across.multiply(endDepth);

        triangles.add(from.subtract(fromAcross));
        triangles.add(to.subtract(toAcross));
        triangles.add(to.add(toAcross));
        triangles.add(from.subtract(fromAcross));
        triangles.add(to.add(toAcross));
        triangles.add(from.add(fromAcross));
    }

    /**
    Adds the numbers of the two vertices of a frame, each one beyond its end of the highest line of the frame, or nothing
    for an end that is out of the view.
    @param out list that receives the labels, in pixels of the viewport from its upper left corner
    @param camera the camera that shows the map, with its vectors updated
    @param measurer the measurer of the texts of the adapter
    */
    public static paintLabels(
        out: Gizmo2DDrawList,
        frame: DoomMapLineFrame,
        camera: Camera,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const start = frame.getStart();
        const end = frame.getEnd();
        const startPixel = camera.projectPoint(DoomMapLinePainter.pointOf(start, start.getHighest()));
        const endPixel = camera.projectPoint(DoomMapLinePainter.pointOf(end, end.getHighest()));
        let outwards = new Vector3Dd(0.0, 0.0, 0.0);

        if (startPixel !== null && endPixel !== null && endPixel.subtract(startPixel).length() > 0.0) {
            outwards = endPixel.subtract(startPixel).normalized();
        }
        if (startPixel !== null) {
            DoomMapLinePainter.addLabel(out, start.getIndex(), startPixel, outwards.multiply(-1.0), measurer);
        }
        if (endPixel !== null) {
            DoomMapLinePainter.addLabel(out, end.getIndex(), endPixel, outwards, measurer);
        }
    }

    /**
    Without a direction the number goes over the end
    */
    private static addLabel(
        out: Gizmo2DDrawList,
        vertex: number,
        pixel: Vector3Dd,
        outwards: Vector3Dd,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const text = String(vertex);
        const direction = outwards.length() > 0.0 ? outwards : new Vector3Dd(0.0, -1.0, 0.0);
        const distance =
            DoomMapLinePainter.LABEL_GAP +
            (Math.abs(direction.x()) * measurer.getTextWidth(text, DoomMapLinePainter.FONT_SIZE)) / 2.0 +
            (Math.abs(direction.y()) * measurer.getTextHeight(DoomMapLinePainter.FONT_SIZE)) / 2.0;
        out.addOverlayLabel(
            pixel.x() + distance * direction.x(),
            pixel.y() + distance * direction.y(),
            text,
            DoomMapLinePainter.YELLOW,
            DoomMapLinePainter.FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER,
        );
    }
}
