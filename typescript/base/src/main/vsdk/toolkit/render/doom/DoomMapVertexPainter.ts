import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import type { DoomMapVertexColumn } from "../../environment/geometry/doom/DoomMapVertexColumn.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { Gizmo3DDrawList } from "../gizmo/Gizmo3DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomMapVertexPainter`.

Presents a vertex of a map of the Doom engine, which is a column of vertices of its 3D model (DoomMapVertexColumn): a
red point at each height, the edges of a white box around them, from the lowest one to the highest one, and the index
of the vertex in white beside the highest one, over the scene. Seen from above it is a white square with a red point
at its center and its index.

The box is getBoxSize wide: BOX_SIZE map units, or more in an orthogonal view that shows the map so small that the
square would be lost. A vertex drawn alone is emphasized: its points, lines and text are larger.

The backends that draw the lists are the `DoomMapVertexRenderer`s of each adapter (`WebGLDoomMapVertexRenderer`...).
*/
export class DoomMapVertexPainter {
    /** The width of a box, in map units */
    public static readonly BOX_SIZE = 8.0;
    /** The least width of a box in an orthogonal view, in pixels */
    public static readonly MINIMUM_BOX_PIXELS = 10.0;
    public static readonly POINT_SIZE = 4.0;
    public static readonly EMPHASIZED_POINT_SIZE = 9.0;
    public static readonly LINE_WIDTH = 1.0;
    public static readonly EMPHASIZED_LINE_WIDTH = 2.0;
    public static readonly FONT_SIZE = 11;
    public static readonly EMPHASIZED_FONT_SIZE = 22;
    /** The distance from the box to its index, in pixels */
    public static readonly LABEL_GAP = 3.0;
    public static readonly NOTE_FONT_SIZE = 16;
    /** The distance from a vertex to its note, in pixels */
    public static readonly NOTE_GAP = 8.0;
    private static readonly POINT_DEPTH_BIAS = -2.0e-4;
    private static readonly LINE_DEPTH_BIAS = -1.0e-4;
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly RED = new ColorRgb(1.0, 0.0, 0.0);

    private constructor() {}

    /**
    The width of the boxes for a camera, in map units
    */
    public static getBoxSize(camera: Camera): number {
        const self = DoomMapVertexPainter;
        if (camera.getProjectionMode() !== Camera.PROJECTION_MODE_ORTHOGONAL) {
            return self.BOX_SIZE;
        }
        const unitsPerPixel = 2.0 / (camera.getOrthogonalZoom() * Math.max(1.0, camera.getViewportYSize()));
        return Math.max(self.BOX_SIZE, self.MINIMUM_BOX_PIXELS * unitsPerPixel);
    }

    /**
    Adds the box of a column.
    @param outRef list that receives the edges, in map units
    @param boxSize the width of the box, in map units
    */
    /// BORROW: `outRef`: valid during the call
    public static paintBox(
        outRef: Gizmo3DDrawList,
        column: DoomMapVertexColumn,
        boxSize: number,
        emphasized: boolean,
    ): void {
        const self = DoomMapVertexPainter;
        const half = boxSize / 2.0;
        const x = column.getPosition().x();
        const y = column.getPosition().y();
        const width = emphasized ? self.EMPHASIZED_LINE_WIDTH : self.LINE_WIDTH;
        const cornerX = [x - half, x + half, x + half, x - half];
        const cornerY = [y - half, y - half, y + half, y + half];

        for (let i = 0; i < 4; i++) {
            const next = (i + 1) % 4;
            const low = new Vector3Dd(cornerX[i]!, cornerY[i]!, column.getLowest());
            const high = new Vector3Dd(cornerX[i]!, cornerY[i]!, column.getHighest());
            const nextLow = new Vector3Dd(cornerX[next]!, cornerY[next]!, column.getLowest());
            const nextHigh = new Vector3Dd(cornerX[next]!, cornerY[next]!, column.getHighest());
            outRef.addSegment(low, nextLow, self.WHITE, width, self.LINE_DEPTH_BIAS);
            outRef.addSegment(high, nextHigh, self.WHITE, width, self.LINE_DEPTH_BIAS);
            outRef.addSegment(low, high, self.WHITE, width, self.LINE_DEPTH_BIAS);
        }
    }

    /**
    Adds the points of a column, one for each of its 3D vertices.
    @param outRef list that receives the points, in map units
    */
    /// BORROW: `outRef`: valid during the call
    public static paintPoints(outRef: Gizmo3DDrawList, column: DoomMapVertexColumn, emphasized: boolean): void {
        const self = DoomMapVertexPainter;
        for (let i = 0; i < column.getHeightCount(); i++) {
            outRef.addPoint(
                new Vector3Dd(column.getPosition().x(), column.getPosition().y(), column.getHeight(i)),
                self.RED,
                emphasized ? self.EMPHASIZED_POINT_SIZE : self.POINT_SIZE,
                self.POINT_DEPTH_BIAS,
            );
        }
    }

    /**
    Adds the index of a column beside its highest vertex, or nothing when that vertex is out of the view.
    @param outRef list that receives the label, in pixels of the viewport from its upper left corner
    @param cameraRef the camera that shows the map, with its vectors updated
    @param boxSize the width of the box, in map units
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintLabel(
        outRef: Gizmo2DDrawList,
        column: DoomMapVertexColumn,
        cameraRef: Camera,
        boxSize: number,
        emphasized: boolean,
    ): void {
        const self = DoomMapVertexPainter;
        const top = new Vector3Dd(column.getPosition().x(), column.getPosition().y(), column.getHighest());
        const pixel = cameraRef.projectPoint(top);
        if (pixel === null) {
            return;
        }
        let gap = self.LABEL_GAP;
        if (cameraRef.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL) {
            gap += ((boxSize / 2.0) * cameraRef.getOrthogonalZoom() * cameraRef.getViewportYSize()) / 2.0;
        }
        outRef.addOverlayLabel(
            pixel.x() + gap,
            pixel.y(),
            String(column.getIndex()),
            self.WHITE,
            emphasized ? self.EMPHASIZED_FONT_SIZE : self.FONT_SIZE,
            Gizmo2DDrawList.Alignment.LOWER_LEFT,
        );
    }

    /**
    Adds a note about a vertex of the 3D model, centered over it (under it near the top of the view) and moved to be
    whole inside the view, or nothing when the vertex is out of the view.
    @param outRef list that receives the note, in pixels of the viewport from its upper left corner
    @param position where the vertex is, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param measurerRef the measurer of the texts of the adapter
    */
    /// BORROW: `outRef`, `cameraRef`, `measurerRef`: valid during the call
    public static paintNote(
        outRef: Gizmo2DDrawList,
        position: Vector3Dd,
        text: string,
        cameraRef: Camera,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const self = DoomMapVertexPainter;
        const pixel = cameraRef.projectPoint(position);
        if (pixel === null) {
            return;
        }
        const half = measurerRef.getTextWidth(text, self.NOTE_FONT_SIZE) / 2.0 + self.NOTE_GAP;
        const x = Math.max(half, Math.min(cameraRef.getViewportXSize() - half, pixel.x()));
        const distance = self.NOTE_GAP + measurerRef.getTextHeight(self.NOTE_FONT_SIZE) / 2.0;
        const y = pixel.y() < 2.0 * distance ? pixel.y() + distance : pixel.y() - distance;
        outRef.addOverlayLabel(x, y, text, self.WHITE, self.NOTE_FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
    }
}
