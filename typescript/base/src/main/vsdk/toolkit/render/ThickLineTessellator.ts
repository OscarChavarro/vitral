import type { Matrix4x4d } from "../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector4Dd } from "../mathCore/linealAlgebra/Vector4Dd.js";
import { HomogeneousPolygonClipper } from "../environment/geometry/geometricProcessing/polygonClippers/homogeneousPolygonClipper/HomogeneousPolygonClipper.js";

/**
Port of `vsdk.toolkit.render.ThickLineTessellator`.

Turns a set of segments into the triangles of lines of a given width in
pixels, for the presentations that can not draw wide lines (the core
profiles of OpenGL and WebGL accept only lines of one pixel).

Each segment is clipped in homogeneous coordinates (see
`HomogeneousPolygonClipper`), divided by w and widened in the image plane: it
becomes a rectangle of two triangles, perpendicular to its direction in
pixels, whose vertices are given in normalized device coordinates (the depth
of each end is kept, so the depth test still applies to the line).
*/
export class ThickLineTessellator {
    private static readonly MINIMUM_LENGTH_IN_PIXELS = 1.0e-9;

    private readonly positions: Float32Array;
    private readonly colors: Float32Array;

    /**
    @param modelViewProjection matrix that takes the positions to clip space
    @param inPositions x, y, z of the two ends of each segment
    @param inColors r, g, b of each end of each segment
    @param lineWidth width of the lines, in pixels
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public constructor(
        modelViewProjection: Matrix4x4d,
        inPositions: Float32Array,
        inColors: Float32Array,
        lineWidth: number,
        viewportWidth: number,
        viewportHeight: number,
    ) {
        const p = new Float32Array(Math.floor(inPositions.length / 6) * 18);
        const c = new Float32Array(p.length);
        let n = 0;
        const width = Math.max(1.0, viewportWidth);
        const height = Math.max(1.0, viewportHeight);
        const halfWidth = lineWidth / 2.0;

        for (let i = 0; i + 5 < inPositions.length; i += 6) {
            const clip0 = modelViewProjection.multiply(
                new Vector4Dd(inPositions[i]!, inPositions[i + 1]!, inPositions[i + 2]!, 1.0),
            );
            const clip1 = modelViewProjection.multiply(
                new Vector4Dd(inPositions[i + 3]!, inPositions[i + 4]!, inPositions[i + 5]!, 1.0),
            );
            const clipped = HomogeneousPolygonClipper.clipSegment(clip0, clip1);
            if (clipped === null) {
                continue;
            }

            const ndc0 = clipped[0]!.dividedByW();
            const ndc1 = clipped[1]!.dividedByW();
            const dxPixels = ((ndc1.x() - ndc0.x()) * width) / 2.0;
            const dyPixels = ((ndc1.y() - ndc0.y()) * height) / 2.0;
            const lengthPixels = Math.hypot(dxPixels, dyPixels);
            if (lengthPixels <= ThickLineTessellator.MINIMUM_LENGTH_IN_PIXELS) {
                continue;
            }

            const offsetX = ((-dyPixels / lengthPixels) * halfWidth * 2.0) / width;
            const offsetY = ((dxPixels / lengthPixels) * halfWidth * 2.0) / height;

            // Two triangles: 0+, 0-, 1+ and 1+, 0-, 1-
            n = ThickLineTessellator.addVertex(p, c, n, ndc0, offsetX, offsetY, inColors, i);
            n = ThickLineTessellator.addVertex(p, c, n, ndc0, -offsetX, -offsetY, inColors, i);
            n = ThickLineTessellator.addVertex(p, c, n, ndc1, offsetX, offsetY, inColors, i + 3);
            n = ThickLineTessellator.addVertex(p, c, n, ndc1, offsetX, offsetY, inColors, i + 3);
            n = ThickLineTessellator.addVertex(p, c, n, ndc0, -offsetX, -offsetY, inColors, i);
            n = ThickLineTessellator.addVertex(p, c, n, ndc1, -offsetX, -offsetY, inColors, i + 3);
        }
        this.positions = p.slice(0, n);
        this.colors = c.slice(0, n);
    }

    private static addVertex(
        p: Float32Array,
        c: Float32Array,
        n: number,
        ndc: Vector4Dd,
        offsetX: number,
        offsetY: number,
        inColors: Float32Array,
        colorIndex: number,
    ): number {
        p[n] = ndc.x() + offsetX;
        p[n + 1] = ndc.y() + offsetY;
        p[n + 2] = ndc.z();
        c[n] = inColors[colorIndex]!;
        c[n + 1] = inColors[colorIndex + 1]!;
        c[n + 2] = inColors[colorIndex + 2]!;
        return n + 3;
    }

    /**
    @return x, y, z of the vertices of the triangles, in normalized device
    coordinates
    */
    public getPositions(): Float32Array {
        return this.positions;
    }

    /**
    @return r, g, b of the vertices of the triangles
    */
    public getColors(): Float32Array {
        return this.colors;
    }
}
