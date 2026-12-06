import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Matrix4x4d } from "../../common/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import type { Viewport } from "../../gui/viewport/Viewport.js";
import type { ViewportSet } from "../../gui/viewport/ViewportSet.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { GizmoPrimitiveSink } from "../gizmo/GizmoPrimitiveSink.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";

/**
Port of `vsdk.toolkit.render.viewport.ViewportDecorationPainter`.

Presentation of the decorations of the viewports of a `ViewportSet`, shared
by every adapter that draws them:

- The border of a viewport (`paintBorder`): a frame, highlighted when the
  viewport is the selected one, around a black area, in the normalized
  device coordinates of the whole surface of the set.
- The reference grid (`paintGrid`): lines over the plane z = 0 (turned to
  face the camera in the orthogonal side views), in world coordinates.
- The title (`paintTitle`): a label at the upper left corner of the
  viewport, whose area (its border included, so it can be easily pointed)
  is informed to the viewport, for interaction.

The adapters draw the primitives with their 3D and 2D draw list renderers.
*/
export class ViewportDecorationPainter {
    // Sizes, in pixels, designed for legacy resolutions; they are enlarged
    // for bigger screens by the element scaler of the viewport set
    public static readonly BASE_TITLE_FONT_SIZE = 14;
    public static readonly BASE_TITLE_BORDER_X = 4;
    public static readonly BASE_TITLE_BORDER_Y = 1;

    /// Number of cells of the grid along each axis (an even number)
    public static readonly GRID_CELLS = 14;
    /// Side of a cell of the grid
    public static readonly GRID_CELL_SIZE = 1.0;
    public static readonly GRID_COLOR = new ColorRgb(0.37, 0.37, 0.37);
    public static readonly GRID_AXES_COLOR = new ColorRgb(0, 0, 0);

    public static readonly SELECTED_BORDER_COLOR = new ColorRgb(1.0, 0.96, 0.0);
    public static readonly BORDER_COLOR = new ColorRgb(0.21, 0.25, 0.29);
    public static readonly BORDER_INTERIOR_COLOR = new ColorRgb(0, 0, 0);

    private constructor() {}

    /**
    Adds the border of a viewport: a rectangle covering its area, in the
    color of the border (highlighted if the viewport is the selected one),
    and a black rectangle inside it, two border widths away from its edges.
    Nothing is added for an inactive viewport, or one without border.
    @param out sink receiving the polygons, in the normalized device
    coordinates of the whole surface of the set (z = 0)
    @param viewportSet set the viewport belongs to
    @param viewport the viewport
    */
    public static paintBorder(
        out: GizmoPrimitiveSink | null,
        viewportSet: ViewportSet | null,
        viewport: Viewport | null,
    ): void {
        if (
            out === null ||
            viewportSet === null ||
            viewport === null ||
            !viewport.isActive() ||
            viewport.getBorder() <= 0
        ) {
            return;
        }
        const epsilonx = 2.0 / viewportSet.getSizeXInPixels();
        const epsilony = 2.0 / viewportSet.getSizeYInPixels();
        const dx = viewport.getBorder() * epsilonx;
        const dy = viewport.getBorder() * epsilony;
        const x1 = viewport.getStartXPercent() * 2 - 1;
        const y1 = viewport.getStartYPercent() * 2 - 1;
        const x2 = x1 + viewport.getSizeXPercent() * 2;
        const y2 = y1 + viewport.getSizeYPercent() * 2;
        const outer = viewportSet.isSelected(viewport)
            ? ViewportDecorationPainter.SELECTED_BORDER_COLOR
            : ViewportDecorationPainter.BORDER_COLOR;

        out.addPolygon(ViewportDecorationPainter.rectangle(x1, y1, x2, y2), outer, 1.0);
        out.addPolygon(
            ViewportDecorationPainter.rectangle(x1 + 2 * dx, y1 + 2 * dy, x2 - 2 * dx, y2 - 2 * dy),
            ViewportDecorationPainter.BORDER_INTERIOR_COLOR,
            1.0,
        );
    }

    private static rectangle(x1: number, y1: number, x2: number, y2: number): Vector3Dd[] {
        return [new Vector3Dd(x1, y1, 0), new Vector3Dd(x2, y1, 0), new Vector3Dd(x2, y2, 0), new Vector3Dd(x1, y2, 0)];
    }

    /**
    @param camera camera that views the grid
    @return the transformation of the grid: the identity (plane z = 0),
    except for an orthogonal camera that looks at it from a side, for which
    the grid is turned to face it
    */
    public static calculateGridTransform(camera: Camera): Matrix4x4d {
        const r = camera.getRotation();
        const yaw = JavaMath.toDegrees(r.obtainEulerYawAngle());
        const pitch = JavaMath.toDegrees(r.obtainEulerPitchAngle());

        if (camera.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL && pitch > -45 && pitch < 45) {
            if ((yaw > 45 && yaw < 135) || (yaw < -45 && yaw > -135)) {
                return new Matrix4x4d().axisRotation(JavaMath.toRadians(90), 1, 0, 0);
            }
            return new Matrix4x4d().axisRotation(JavaMath.toRadians(90), 0, 1, 0);
        }
        return new Matrix4x4d();
    }

    /**
    Adds the reference grid: `GRID_CELLS` x `GRID_CELLS` cells of
    `GRID_CELL_SIZE` centered at the origin, in `GRID_COLOR`, with the two
    lines through the origin in `GRID_AXES_COLOR`, drawn last.
    @param out sink receiving the segments, one pixel wide, in world
    coordinates
    @param camera camera that views the grid (see `calculateGridTransform`)
    */
    public static paintGrid(out: GizmoPrimitiveSink | null, camera: Camera | null): void {
        if (out === null || camera === null) {
            return;
        }
        const m = ViewportDecorationPainter.calculateGridTransform(camera);
        const nx = ViewportDecorationPainter.GRID_CELLS;
        const ny = ViewportDecorationPainter.GRID_CELLS;
        const dx = ViewportDecorationPainter.GRID_CELL_SIZE;
        const dy = ViewportDecorationPainter.GRID_CELL_SIZE;
        const minx = -(nx / 2) * dx;
        const maxx = (nx / 2) * dx;
        const miny = -(ny / 2) * dy;
        const maxy = (ny / 2) * dy;
        const halfx = Math.trunc(nx / 2);
        const halfy = Math.trunc(ny / 2);
        const gridColor = ViewportDecorationPainter.GRID_COLOR;
        const axesColor = ViewportDecorationPainter.GRID_AXES_COLOR;

        for (let x = 0; x <= nx; x++) {
            if (x === halfx) continue;
            ViewportDecorationPainter.addGridLine(out, m, minx + x * dx, miny, minx + x * dx, maxy, gridColor);
        }
        for (let y = 0; y <= ny; y++) {
            if (y === halfy) continue;
            ViewportDecorationPainter.addGridLine(out, m, minx, minx + y * dy, maxx, minx + y * dy, gridColor);
        }
        ViewportDecorationPainter.addGridLine(out, m, minx + halfx * dx, miny, minx + halfx * dx, maxy, axesColor);
        ViewportDecorationPainter.addGridLine(out, m, minx, minx + halfy * dy, maxx, minx + halfy * dy, axesColor);
    }

    private static addGridLine(
        out: GizmoPrimitiveSink,
        m: Matrix4x4d,
        x0: number,
        y0: number,
        x1: number,
        y1: number,
        color: ColorRgb,
    ): void {
        out.addSegment(m.multiply(new Vector3Dd(x0, y0, 0)), m.multiply(new Vector3Dd(x1, y1, 0)), color, 1.0, 0.0);
    }

    /**
    Adds the title of a viewport, as given by the viewport set (it follows
    the active camera and the language selected by the user), in the color
    the set gives it (it depends on whether the viewport is selected) and in
    a size that follows the screen resolution (see `ViewportElementScaler`),
    and informs the viewport of the area of the title.
    @param out list receiving the label, in pixels of the viewport from its
    upper left corner
    @param viewportSet set the viewport belongs to
    @param viewport the viewport
    @param measurer measures the text as the backend draws it
    */
    public static paintTitle(
        out: Gizmo2DDrawList | null,
        viewportSet: ViewportSet | null,
        viewport: Viewport | null,
        measurer: InputGizmo2DPainter.TextMeasurer | null,
    ): void {
        if (out === null || viewportSet === null || viewport === null || measurer === null) {
            return;
        }
        const elementScaler = viewportSet.getElementScaler();
        const title = viewportSet.getTitleFor(viewport);
        const fontSize = elementScaler.scaleSize(ViewportDecorationPainter.BASE_TITLE_FONT_SIZE);
        const borderx = elementScaler.scaleSize(ViewportDecorationPainter.BASE_TITLE_BORDER_X);
        const bordery = elementScaler.scaleSize(ViewportDecorationPainter.BASE_TITLE_BORDER_Y);
        const width = measurer.getTextWidth(title, fontSize);
        const height = measurer.getTextHeight(fontSize);

        // The area of the title (its border included, so it can be easily
        // pointed) is informed to the model, for interaction
        viewport.setTitleArea(0, 0, width + 2 * borderx, height + 2 * bordery);
        out.addOverlayLabel(
            borderx,
            height + bordery,
            title,
            viewportSet.getTitleColorFor(viewport),
            fontSize,
            Gizmo2DDrawList.Alignment.LOWER_LEFT,
        );
    }
}
