import { ColorRgb } from "../common/color/ColorRgb.js";
import { Vector3Dd } from "../common/linealAlgebra/Vector3Dd.js";
import { SelectionCorners } from "./SelectionCorners.js";
import type { GizmoPrimitiveSink } from "./gizmo/GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.BoundingBoxPainter`.

Presentations of a bounding box (as given by `Geometry.getMinMax()`:
minimum x, y, z followed by maximum x, y, z), shared by every adapter that
draws them, as one pixel wide segments in the space of the box:

- Its twelve edges (`paintEdges`), in `EDGES_COLOR`.
- The mark of a selected object (`paintSelectionCorners`): the lines at its
  corners built by `SelectionCorners`, in its default color.

Nothing is added for a missing or incomplete box.
*/
export class BoundingBoxPainter {
    public static readonly EDGES_COLOR = new ColorRgb(1, 1, 0);

    private constructor() {}

    /**
    Adds the edges along x, then along y, then along z, with a color and a
    depth bias (Java overloads `paintEdges(out, minmax)`, which uses
    `EDGES_COLOR` and no bias, and `paintEdges(out, minmax, color,
    depthBias)`).
    @param out sink receiving the segments
    @param minmax the box
    @param color color of the edges (i.e.
    `RendererConfiguration.getBoundingVolumeColor()`)
    @param depthBias depth bias of the edges (see
    `GizmoPrimitiveSink.addSegment`)
    */
    public static paintEdges(
        out: GizmoPrimitiveSink | null,
        minmax: ArrayLike<number> | null,
        color: ColorRgb = BoundingBoxPainter.EDGES_COLOR,
        depthBias = 0.0,
    ): void {
        if (out === null || minmax === null || minmax.length < 6) {
            return;
        }
        const x0 = minmax[0]!;
        const y0 = minmax[1]!;
        const z0 = minmax[2]!;
        const x1 = minmax[3]!;
        const y1 = minmax[4]!;
        const z1 = minmax[5]!;
        const e = BoundingBoxPainter.addEdge;
        const c = color;
        const b = depthBias;

        e(out, c, b, x0, y0, z0, x1, y0, z0);
        e(out, c, b, x0, y0, z1, x1, y0, z1);
        e(out, c, b, x0, y1, z0, x1, y1, z0);
        e(out, c, b, x0, y1, z1, x1, y1, z1);

        e(out, c, b, x0, y0, z0, x0, y1, z0);
        e(out, c, b, x1, y0, z0, x1, y1, z0);
        e(out, c, b, x0, y0, z1, x0, y1, z1);
        e(out, c, b, x1, y0, z1, x1, y1, z1);

        e(out, c, b, x0, y0, z0, x0, y0, z1);
        e(out, c, b, x1, y0, z0, x1, y0, z1);
        e(out, c, b, x0, y1, z0, x0, y1, z1);
        e(out, c, b, x1, y1, z0, x1, y1, z1);
    }

    private static addEdge(
        out: GizmoPrimitiveSink,
        color: ColorRgb,
        depthBias: number,
        ax: number,
        ay: number,
        az: number,
        bx: number,
        by: number,
        bz: number,
    ): void {
        out.addSegment(new Vector3Dd(ax, ay, az), new Vector3Dd(bx, by, bz), color, 1.0, depthBias);
    }

    /**
    Adds the lines of the corners of the selection mark (see
    `SelectionCorners.buildSegments`), with a depth bias (Java overloads
    `paintSelectionCorners(out, minmax)`, with no bias, and
    `paintSelectionCorners(out, minmax, depthBias)`).
    @param out sink receiving the segments
    @param minmax the box
    @param depthBias depth bias of the lines (see
    `GizmoPrimitiveSink.addSegment`)
    */
    public static paintSelectionCorners(
        out: GizmoPrimitiveSink | null,
        minmax: ArrayLike<number> | null,
        depthBias = 0.0,
    ): void {
        if (out === null) {
            return;
        }
        const segments = SelectionCorners.buildSegments(minmax);
        const c = SelectionCorners.getDefaultColor();

        for (let i = 0; i + 1 < segments.length; i += 2) {
            out.addSegment(segments[i]!, segments[i + 1]!, c, 1.0, depthBias);
        }
    }
}
