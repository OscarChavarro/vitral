import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import { CameraRaySampler } from "../../environment/camera/CameraRaySampler.js";
import type { DoomMapLineFrame } from "../../environment/geometry/doom/DoomMapLineFrame.js";
import type { DoomMapLineSideFrame } from "../../environment/geometry/doom/DoomMapLineSideFrame.js";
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

An oriented edge (DoomMapLineSideFrame) is the frame of its line with a mark at each height: a short line from the middle
of the edge into its sector, perpendicular to it. The sector is at the right of the edge, so the mark tells its direction.
An edge selected in the ring of its sector has SELECTED_SIDE_WIDTH, and the others RING_SIDE_WIDTH.

The backends that draw the lists are the `DoomMapLineRenderer`s of each adapter (`WebGLDoomMapLineRenderer`...).
*/
export class DoomMapLinePainter {
    /** The thickness of a line, in pixels */
    public static readonly WIDTH = 3.0;
    public static readonly EMPHASIZED_WIDTH = 6.0;
    /** The thickness of an oriented edge selected in the ring of its sector, and of the other edges of the ring */
    public static readonly SELECTED_SIDE_WIDTH = 12.0;
    public static readonly RING_SIDE_WIDTH = 1.5;
    /** The length of the mark of an oriented edge, in pixels */
    public static readonly MARK_LENGTH = 12.0;
    public static readonly EMPHASIZED_MARK_LENGTH = 24.0;
    /** The longest mark of an edge, as a part of its length, so that the marks of short edges do not cover them */
    public static readonly MARK_PROPORTION = 0.4;
    public static readonly FONT_SIZE = 22;
    /** The distance from an end of the line to the number of its vertex, in pixels */
    public static readonly LABEL_GAP = 10.0;
    private static readonly YELLOW = new ColorRgb(1.0, 1.0, 0.0);

    private constructor() {}

    /**
    Adds the quadrilaterals of some frames, as one list of triangles.
    @param outRef list that receives the triangles, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param emphasized whether the lines are thicker, as a line alone is
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintFrames(
        outRef: Gizmo3DDrawList,
        frames: ArrayList<DoomMapLineFrame>,
        cameraRef: Camera,
        emphasized: boolean,
    ): void {
        const view = new CameraRaySampler(cameraRef);
        const near = cameraRef.getNearPlaneDistance();
        const width = emphasized ? DoomMapLinePainter.EMPHASIZED_WIDTH : DoomMapLinePainter.WIDTH;
        const triangles = new ArrayList<Vector3Dd>();

        for (let i = 0; i < frames.size(); i++) {
            DoomMapLinePainter.addFrame(triangles, frames.get(i), view, near, width);
        }
        outRef.addTriangles(triangles.toArray(), DoomMapLinePainter.YELLOW, 1.0);
    }

    /**
    Adds the quadrilaterals of some oriented edges, with their marks, as one list of triangles.
    @param outRef list that receives the triangles, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param width the thickness of the lines, in pixels: WIDTH, SELECTED_SIDE_WIDTH or RING_SIDE_WIDTH
    @param markLength the length of the marks, in pixels: MARK_LENGTH or EMPHASIZED_MARK_LENGTH
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintSides(
        outRef: Gizmo3DDrawList,
        sides: ArrayList<DoomMapLineSideFrame>,
        cameraRef: Camera,
        width: number,
        markLength: number,
    ): void {
        const view = new CameraRaySampler(cameraRef);
        const near = cameraRef.getNearPlaneDistance();
        const triangles = new ArrayList<Vector3Dd>();

        for (let i = 0; i < sides.size(); i++) {
            DoomMapLinePainter.addFrame(triangles, sides.get(i).getFrame(), view, near, width);
            DoomMapLinePainter.addMarks(triangles, sides.get(i).getFrame(), view, near, width, markLength);
        }
        outRef.addTriangles(triangles.toArray(), DoomMapLinePainter.YELLOW, 1.0);
    }

    /// BORROW: `trianglesRef`: valid during the call
    private static addFrame(
        trianglesRef: ArrayList<Vector3Dd>,
        frame: DoomMapLineFrame,
        view: CameraRaySampler,
        near: number,
        width: number,
    ): void {
        const self = DoomMapLinePainter;
        const start = frame.getStart();
        const end = frame.getEnd();
        for (let i = 0; i < frame.getHeightCount(); i++) {
            const from = self.pointOf(start, start.getHeight(i));
            self.addLine(trianglesRef, from, self.pointOf(end, end.getHeight(i)), view, near, width);
        }
        const startTop = self.pointOf(start, start.getHighest());
        const endTop = self.pointOf(end, end.getHighest());
        self.addLine(trianglesRef, self.pointOf(start, start.getLowest()), startTop, view, near, width);
        self.addLine(trianglesRef, self.pointOf(end, end.getLowest()), endTop, view, near, width);
    }

    /**
    Adds the mark of each height of an edge, from its middle to its right
    */
    /// BORROW: `trianglesRef`: valid during the call
    private static addMarks(
        trianglesRef: ArrayList<Vector3Dd>,
        frame: DoomMapLineFrame,
        view: CameraRaySampler,
        near: number,
        width: number,
        markLength: number,
    ): void {
        const orthogonal = view.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL;
        for (let i = 0; i < frame.getHeightCount(); i++) {
            const start = DoomMapLinePainter.pointOf(frame.getStart(), frame.getHeight(i));
            const along = DoomMapLinePainter.pointOf(frame.getEnd(), frame.getHeight(i)).subtract(start);
            const edgeLength = along.length();
            if (edgeLength <= 0.0) {
                continue;
            }
            const middle = start.add(along.multiply(0.5));
            const depth = middle.subtract(view.getEyePosition()).dotProduct(view.getFront());
            let pixel = view.getViewPlaneHeight() / Math.max(1.0, view.getViewportYSize());
            if (!orthogonal) {
                pixel *= Math.max(near, depth);
            }
            const length = Math.min(markLength * pixel, DoomMapLinePainter.MARK_PROPORTION * edgeLength);
            const right = new Vector3Dd(along.y() / edgeLength, -along.x() / edgeLength, 0.0);
            DoomMapLinePainter.addLine(trianglesRef, middle, middle.add(right.multiply(length)), view, near, width);
        }
    }

    private static pointOf(column: DoomMapVertexColumn, height: number): Vector3Dd {
        return new Vector3Dd(column.getPosition().x(), column.getPosition().y(), height);
    }

    /**
    Adds the two triangles of the quadrilateral of a segment: its ends moved to both sides across the direction of the
    view. Its part behind the near plane of a perspective camera is left out, and a segment seen along its direction has
    no quadrilateral.
    */
    /// BORROW: `trianglesRef`: valid during the call
    private static addLine(
        trianglesRef: ArrayList<Vector3Dd>,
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

        trianglesRef.add(from.subtract(fromAcross));
        trianglesRef.add(to.subtract(toAcross));
        trianglesRef.add(to.add(toAcross));
        trianglesRef.add(from.subtract(fromAcross));
        trianglesRef.add(to.add(toAcross));
        trianglesRef.add(from.add(fromAcross));
    }

    /**
    Adds the numbers of the two vertices of a frame, each one beyond its end of the highest line of the frame, or nothing
    for an end that is out of the view.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    @param cameraRef the camera that shows the map, with its vectors updated
    @param measurerRef the measurer of the texts of the adapter
    */
    /// BORROW: `outRef`, `cameraRef`, `measurerRef`: valid during the call
    public static paintLabels(
        outRef: Gizmo2DDrawList,
        frame: DoomMapLineFrame,
        cameraRef: Camera,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const start = frame.getStart();
        const end = frame.getEnd();
        const startPixel = cameraRef.projectPoint(DoomMapLinePainter.pointOf(start, start.getHighest()));
        const endPixel = cameraRef.projectPoint(DoomMapLinePainter.pointOf(end, end.getHighest()));
        let outwards = new Vector3Dd(0.0, 0.0, 0.0);

        if (startPixel !== null && endPixel !== null && endPixel.subtract(startPixel).length() > 0.0) {
            outwards = endPixel.subtract(startPixel).normalized();
        }
        if (startPixel !== null) {
            DoomMapLinePainter.addLabel(outRef, start.getIndex(), startPixel, outwards.multiply(-1.0), measurerRef);
        }
        if (endPixel !== null) {
            DoomMapLinePainter.addLabel(outRef, end.getIndex(), endPixel, outwards, measurerRef);
        }
    }

    /**
    Without a direction the number goes over the end
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call
    private static addLabel(
        outRef: Gizmo2DDrawList,
        vertex: number,
        pixel: Vector3Dd,
        outwards: Vector3Dd,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const text = String(vertex);
        const direction = outwards.length() > 0.0 ? outwards : new Vector3Dd(0.0, -1.0, 0.0);
        const distance =
            DoomMapLinePainter.LABEL_GAP +
            (Math.abs(direction.x()) * measurerRef.getTextWidth(text, DoomMapLinePainter.FONT_SIZE)) / 2.0 +
            (Math.abs(direction.y()) * measurerRef.getTextHeight(DoomMapLinePainter.FONT_SIZE)) / 2.0;
        outRef.addOverlayLabel(
            pixel.x() + distance * direction.x(),
            pixel.y() + distance * direction.y(),
            text,
            DoomMapLinePainter.YELLOW,
            DoomMapLinePainter.FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER,
        );
    }
}
