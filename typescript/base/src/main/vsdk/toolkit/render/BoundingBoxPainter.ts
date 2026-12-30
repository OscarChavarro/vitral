import { ColorRgb } from "../common/color/ColorRgb.js";
import { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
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
    @param outRef sink receiving the segments
    @param minmaxRef the box
    @param color color of the edges (i.e.
    `RendererConfiguration.getBoundingVolumeColor()`)
    @param depthBias depth bias of the edges (see
    `GizmoPrimitiveSink.addSegment`)
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call
    public static paintEdges(
        outRef: GizmoPrimitiveSink | null,
        minmaxRef: ArrayLike<number> | null,
        color: ColorRgb = BoundingBoxPainter.EDGES_COLOR,
        depthBias = 0.0,
    ): void {
        if (outRef === null || minmaxRef === null || minmaxRef.length < 6) {
            return;
        }
        const x0 = minmaxRef[0]!;
        const y0 = minmaxRef[1]!;
        const z0 = minmaxRef[2]!;
        const x1 = minmaxRef[3]!;
        const y1 = minmaxRef[4]!;
        const z1 = minmaxRef[5]!;
        const e = BoundingBoxPainter.addEdge;
        const c = color;
        const b = depthBias;

        e(outRef, c, b, x0, y0, z0, x1, y0, z0);
        e(outRef, c, b, x0, y0, z1, x1, y0, z1);
        e(outRef, c, b, x0, y1, z0, x1, y1, z0);
        e(outRef, c, b, x0, y1, z1, x1, y1, z1);

        e(outRef, c, b, x0, y0, z0, x0, y1, z0);
        e(outRef, c, b, x1, y0, z0, x1, y1, z0);
        e(outRef, c, b, x0, y0, z1, x0, y1, z1);
        e(outRef, c, b, x1, y0, z1, x1, y1, z1);

        e(outRef, c, b, x0, y0, z0, x0, y0, z1);
        e(outRef, c, b, x1, y0, z0, x1, y0, z1);
        e(outRef, c, b, x0, y1, z0, x0, y1, z1);
        e(outRef, c, b, x1, y1, z0, x1, y1, z1);
    }

    /// BORROW: `outRef`: valid during the call
    private static addEdge(
        outRef: GizmoPrimitiveSink,
        color: ColorRgb,
        depthBias: number,
        ax: number,
        ay: number,
        az: number,
        bx: number,
        by: number,
        bz: number,
    ): void {
        outRef.addSegment(new Vector3Dd(ax, ay, az), new Vector3Dd(bx, by, bz), color, 1.0, depthBias);
    }

    /**
    Adds the lines of the corners of the selection mark (see
    `SelectionCorners.buildSegments`), with a depth bias (Java overloads
    `paintSelectionCorners(out, minmax)`, with no bias, and
    `paintSelectionCorners(out, minmax, depthBias)`).
    @param outRef sink receiving the segments
    @param minmaxRef the box
    @param depthBias depth bias of the lines (see
    `GizmoPrimitiveSink.addSegment`)
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call
    public static paintSelectionCorners(
        outRef: GizmoPrimitiveSink | null,
        minmaxRef: ArrayLike<number> | null,
        depthBias = 0.0,
    ): void {
        if (outRef === null) {
            return;
        }
        const segments = SelectionCorners.buildSegments(minmaxRef);
        const c = SelectionCorners.getDefaultColor();

        for (let i = 0; i + 1 < segments.length; i += 2) {
            outRef.addSegment(segments[i]!, segments[i + 1]!, c, 1.0, depthBias);
        }
    }
}
