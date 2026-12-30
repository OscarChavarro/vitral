import type { ColorRgb } from "../../common/color/ColorRgb.js";
import type { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { GizmoVertexArrayBuilder } from "../../gui/gizmo/GizmoVertexArrayBuilder.js";
import type { GizmoPrimitiveSink } from "./GizmoPrimitiveSink.js";

/**
Kind of a primitive, with the meaning of the OpenGL primitive of the same
name (Java `Gizmo3DDrawList.Kind`).
*/
enum Gizmo3DDrawListKind {
    TRIANGLES,
    TRIANGLE_STRIP,
    TRIANGLE_FAN,
    /** Independent segments, two vertices each */
    LINES,
    /** Independent points, one vertex each */
    POINTS,
}

/**
One primitive of the list (Java `Gizmo3DDrawList.Primitive`). Instances are
created by the `add*` methods of the list.
*/
class Gizmo3DDrawListPrimitive {
    private readonly kind: Gizmo3DDrawListKind;
    private readonly vertices: Vector3Dd[] = [];
    private readonly colors: ColorRgb[] = [];
    private readonly opacity: number;
    private readonly lineWidth: number;
    private readonly depthBias: number;

    public constructor(kind: Gizmo3DDrawListKind, opacity: number, lineWidth: number, depthBias: number) {
        this.kind = kind;
        this.opacity = opacity;
        this.lineWidth = lineWidth;
        this.depthBias = depthBias;
    }

    /** Used by `Gizmo3DDrawList` only (package private in Java) */
    public addVertex(vertex: Vector3Dd, color: ColorRgb): void {
        this.vertices.push(vertex);
        this.colors.push(color);
    }

    public getKind(): Gizmo3DDrawListKind {
        return this.kind;
    }

    public getNumberOfVertices(): number {
        return this.vertices.length;
    }

    public getVertex(i: number): Vector3Dd {
        return this.vertices[i]!;
    }

    public getColor(i: number): ColorRgb {
        return this.colors[i]!;
    }

    public getOpacity(): number {
        return this.opacity;
    }

    /**
    @return true if the primitive is drawn in the translucent pass
    */
    public isTranslucent(): boolean {
        return this.opacity < 1.0;
    }

    /**
    @return width of the lines, in pixels (1 for the triangles, the size
    for the points)
    */
    public getLineWidth(): number {
        return this.lineWidth;
    }

    /**
    @return size of the points, in pixels (the same value as
    `getLineWidth`)
    */
    public getPointSize(): number {
        return this.lineWidth;
    }

    /**
    @return depth bias, in normalized device coordinates (negative is
    towards the viewer)
    */
    public getDepthBias(): number {
        return this.depthBias;
    }

    /**
    @return x, y, z of each vertex
    */
    public buildPositions(): Float32Array {
        const positions = new Float32Array(this.vertices.length * 3);

        for (let i = 0; i < this.vertices.length; i++) {
            GizmoVertexArrayBuilder.putVertex(positions, i, this.vertices[i]!);
        }
        return positions;
    }

    /**
    @return r, g, b of each vertex
    */
    public buildRgbColors(): Float32Array {
        const rgb = new Float32Array(this.colors.length * 3);

        for (let i = 0; i < this.colors.length; i++) {
            GizmoVertexArrayBuilder.putRgb(rgb, i, this.colors[i]!);
        }
        return rgb;
    }

    /**
    @return r, g, b of each vertex, and the opacity as its alpha
    */
    public buildRgbaColors(): Float32Array {
        const rgba = new Float32Array(this.colors.length * 4);

        for (let i = 0; i < this.colors.length; i++) {
            GizmoVertexArrayBuilder.putRgba(rgba, i, this.colors[i]!, this.opacity);
        }
        return rgba;
    }
}

/**
Port of `vsdk.toolkit.render.gizmo.Gizmo3DDrawList`.

List of the world space primitives of a gizmo, in the order its 3D painter
adds them, for the renderers that draw them with a depth buffer (the OpenGL
and WebGL adapters). A renderer only walks the list (see
`getPrimitivesInDrawingOrder`) and translates each primitive to its API:

- The opaque primitives are drawn first, with the depth test and depth
  writes, and then the translucent ones (opacity less than 1), blended over
  them and without depth writes.
- The triangle primitives come with the RGBA colors of their vertices, the
  lines and points with their RGB colors, their width (or size) and their
  depth bias (see
  `Primitive.buildPositions`, `Primitive.buildRgbaColors` and
  `Primitive.buildRgbColors`).

Consecutive segments of the same width and depth bias are kept in one
primitive, so they are drawn at once; the same for the points of the same
size and depth bias (`addPoint`, only for the depth buffer adapters: the
painters that write to any `GizmoPrimitiveSink` use segments and polygons).
*/
export class Gizmo3DDrawList implements GizmoPrimitiveSink {
    private readonly primitives: Gizmo3DDrawListPrimitive[] = [];

    public clear(): void {
        this.primitives.length = 0;
    }

    /**
    @return the primitives, in the order they were added
    */
    public getPrimitives(): Gizmo3DDrawListPrimitive[] {
        return this.primitives;
    }

    /**
    @return the opaque primitives followed by the translucent ones, each
    group in the order they were added
    */
    public getPrimitivesInDrawingOrder(): Gizmo3DDrawListPrimitive[] {
        const ordered: Gizmo3DDrawListPrimitive[] = [];

        /// BORROW: element of `primitives`; valid in this function
        for (const pRef of this.primitives) {
            if (!pRef.isTranslucent()) {
                ordered.push(pRef);
            }
        }
        /// BORROW: element of `primitives`; valid in this function
        for (const pRef of this.primitives) {
            if (pRef.isTranslucent()) {
                ordered.push(pRef);
            }
        }
        return ordered;
    }

    /**
    @return true if any primitive is translucent
    */
    public hasTranslucentPrimitives(): boolean {
        /// BORROW: element of `primitives`; valid in this function
        for (const pRef of this.primitives) {
            if (pRef.isTranslucent()) {
                return true;
            }
        }
        return false;
    }

    private add(kind: Gizmo3DDrawListKind, vertices: Vector3Dd[], color: ColorRgb, opacity: number): void {
        const p = new Gizmo3DDrawListPrimitive(kind, opacity, 1.0, 0.0);

        for (const v of vertices) {
            p.addVertex(v, color);
        }
        this.primitives.push(p);
    }

    /**
    Adds a convex planar polygon, drawn as a triangle fan. Polygons of less
    than 3 vertices are ignored.
    */
    public addPolygon(vertices: Vector3Dd[], color: ColorRgb, opacity: number): void {
        if (vertices.length >= 3) {
            this.add(Gizmo3DDrawListKind.TRIANGLE_FAN, vertices, color, opacity);
        }
    }

    /**
    Adds a triangle strip. Strips of less than 3 vertices are ignored.
    */
    public addStrip(strip: Vector3Dd[], color: ColorRgb, opacity: number): void {
        if (strip.length >= 3) {
            this.add(Gizmo3DDrawListKind.TRIANGLE_STRIP, strip, color, opacity);
        }
    }

    /**
    Adds a triangle fan. Fans of less than 3 vertices are ignored.
    */
    public addFanTriangles(fan: Vector3Dd[], color: ColorRgb, opacity: number): void {
        if (fan.length >= 3) {
            this.add(Gizmo3DDrawListKind.TRIANGLE_FAN, fan, color, opacity);
        }
    }

    /**
    Adds a planar triangle fan, drawn as a triangle fan (its triangles do
    not overlap, so a translucent fan is blended once at each pixel).
    */
    public addFanAsPolygon(fan: Vector3Dd[], color: ColorRgb, opacity: number): void {
        this.addFanTriangles(fan, color, opacity);
    }

    /**
    Adds a list of independent triangles. Lists of less than 3 vertices are
    ignored.
    */
    public addTriangles(triangles: Vector3Dd[], color: ColorRgb, opacity: number): void {
        if (triangles.length >= 3) {
            this.add(Gizmo3DDrawListKind.TRIANGLES, triangles, color, opacity);
        }
    }

    /**
    Adds a segment, to the last primitive if it is made of segments of the
    same width and depth bias.
    */
    public addSegment(p0: Vector3Dd, p1: Vector3Dd, color: ColorRgb, lineWidth: number, depthBias: number): void {
        let last: Gizmo3DDrawListPrimitive | null =
            this.primitives.length === 0 ? null : this.primitives[this.primitives.length - 1]!;

        if (
            last === null ||
            last.getKind() !== Gizmo3DDrawListKind.LINES ||
            last.getLineWidth() !== lineWidth ||
            last.getDepthBias() !== depthBias
        ) {
            last = new Gizmo3DDrawListPrimitive(Gizmo3DDrawListKind.LINES, 1.0, lineWidth, depthBias);
            this.primitives.push(last);
        }
        last.addVertex(p0, color);
        last.addVertex(p1, color);
    }

    /**
    Adds a point, to the last primitive if it is made of points of the same
    size and depth bias.
    @param p the point
    @param color its color
    @param pointSize size, in pixels
    @param depthBias added to its depth, in normalized device coordinates
    (negative is towards the viewer)
    */
    public addPoint(p: Vector3Dd, color: ColorRgb, pointSize: number, depthBias: number): void {
        let last: Gizmo3DDrawListPrimitive | null =
            this.primitives.length === 0 ? null : this.primitives[this.primitives.length - 1]!;

        if (
            last === null ||
            last.getKind() !== Gizmo3DDrawListKind.POINTS ||
            last.getPointSize() !== pointSize ||
            last.getDepthBias() !== depthBias
        ) {
            last = new Gizmo3DDrawListPrimitive(Gizmo3DDrawListKind.POINTS, 1.0, pointSize, depthBias);
            this.primitives.push(last);
        }
        last.addVertex(p, color);
    }
}

// Java nested types: `Gizmo3DDrawList.Kind` and `Gizmo3DDrawList.Primitive`
export namespace Gizmo3DDrawList {
    export const Kind = Gizmo3DDrawListKind;
    export type Kind = Gizmo3DDrawListKind;
    export const Primitive = Gizmo3DDrawListPrimitive;
    export type Primitive = Gizmo3DDrawListPrimitive;
}
