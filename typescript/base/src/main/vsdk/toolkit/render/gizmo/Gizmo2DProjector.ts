import { VSDK } from "../../common/VSDK.js";
import type { ColorRgb } from "../../common/color/ColorRgb.js";
import type { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Vector4Dd } from "../../mathCore/linealAlgebra/Vector4Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import { HomogeneousPolygonClipper } from "../../environment/geometry/geometricProcessing/polygonClippers/homogeneousPolygonClipper/HomogeneousPolygonClipper.js";
import type { Gizmo2DDrawList } from "./Gizmo2DDrawList.js";
import type { GizmoPrimitiveSink } from "./GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.gizmo.Gizmo2DProjector`.

Geometric stage of the 2D gizmo pipeline [FOLE1992].6: takes the world space
primitives the 3D painters of the gizmos build (triangle strips, fans,
segments, see `GizmoPrimitiveSink`), transforms them with the projection
matrix of a camera, clips them in homogeneous coordinates (see
`HomogeneousPolygonClipper`) and maps the result to the pixels of the viewport of
the camera, adding them to a `Gizmo2DDrawList`.

Pixels have the origin at the upper left corner of the viewport and grow
downwards; the viewport size is the one of the camera (see
`Camera.updateViewportResize`).

Java's two constructors are one: `new Gizmo2DProjector(camera, list)` and
`new Gizmo2DProjector(projection, width, height, list)`.
*/
export class Gizmo2DProjector implements GizmoPrimitiveSink {
    private readonly projection: Matrix4x4d;
    private readonly width: number;
    private readonly height: number;
    /// BORROW: draw list of the caller; must outlive this projector
    private readonly gizmo2DDrawListRef: Gizmo2DDrawList;

    /**
    @param cameraRef camera viewing the gizmo, with its viewport size updated,
    or the matrix that takes the primitives to clip space, followed by the
    width and height of the viewport, in pixels
    @param gizmo2DDrawListRef list receiving the projected primitives
    */
    /// BORROW: `cameraRef`: valid during the call
    /// BORROW: `gizmo2DDrawListRef`: kept in attribute `gizmo2DDrawListRef`
    public constructor(cameraRef: Camera, gizmo2DDrawListRef: Gizmo2DDrawList);
    /// BORROW: `gizmo2DDrawListRef`: kept in attribute `gizmo2DDrawListRef`
    public constructor(projection: Matrix4x4d, width: number, height: number, gizmo2DDrawListRef: Gizmo2DDrawList);
    public constructor(
        a: Camera | Matrix4x4d,
        b: Gizmo2DDrawList | number,
        height?: number,
        gizmo2DDrawListRef?: Gizmo2DDrawList,
    ) {
        if (typeof b !== "number") {
            /// BORROW: parameter `a`; valid in this function
            const cameraRef = a as Camera;
            this.projection = cameraRef.calculateProjectionMatrix();
            this.width = cameraRef.getViewportXSize();
            this.height = cameraRef.getViewportYSize();
            this.gizmo2DDrawListRef = b;
        } else {
            this.projection = a as Matrix4x4d;
            this.width = b;
            this.height = height!;
            this.gizmo2DDrawListRef = gizmo2DDrawListRef!;
        }
    }

    /// BORROW (return): attribute `gizmo2DDrawListRef`
    public getGizmo2DDrawList(): Gizmo2DDrawList {
        return this.gizmo2DDrawListRef;
    }

    //= Polygons ==========================================================

    /**
    Adds a simple polygon (convex or not), given by its vertices in order.
    */
    public addPolygon(vertices: Vector3Dd[], color: ColorRgb, opacity: number): void {
        let polygon: Vector4Dd[] = [];

        for (const v of vertices) {
            polygon.push(this.projection.multiply(new Vector4Dd(v)));
        }
        polygon = HomogeneousPolygonClipper.clipPolygon(polygon);
        if (polygon.length === 0) {
            return;
        }
        const n = polygon.length;
        const x: number[] = new Array<number>(n);
        const y: number[] = new Array<number>(n);
        let depth = 0;

        for (let i = 0; i < n; i++) {
            const ndc = polygon[i]!.dividedByW();
            x[i] = this.toPixelX(ndc.x());
            y[i] = this.toPixelY(ndc.y());
            depth += ndc.z();
        }
        this.gizmo2DDrawListRef.addPolygon(x, y, depth / n, color, opacity);
    }

    /**
    Adds a triangle strip, as one quad for each pair of consecutive edges (a
    strip of 4 vertices is one quad), which are drawn with fewer seams than
    its triangles.
    */
    public addStrip(strip: Vector3Dd[], color: ColorRgb, opacity: number): void {
        for (let i = 0; i + 3 < strip.length; i += 2) {
            this.addPolygon([strip[i]!, strip[i + 1]!, strip[i + 3]!, strip[i + 2]!], color, opacity);
        }
        if (strip.length % 2 === 1 && strip.length >= 3) {
            const last = strip.length - 1;
            this.addPolygon([strip[last - 2]!, strip[last - 1]!, strip[last]!], color, opacity);
        }
    }

    /**
    Adds a triangle fan as its triangles (the first vertex is the center or
    apex of the fan).
    */
    public addFanTriangles(fan: Vector3Dd[], color: ColorRgb, opacity: number): void {
        for (let i = 1; i + 1 < fan.length; i++) {
            this.addPolygon([fan[0]!, fan[i]!, fan[i + 1]!], color, opacity);
        }
    }

    /**
    Adds a planar triangle fan as one polygon (its center followed by its
    perimeter), so a translucent fan is not darker along its inner edges.
    */
    public addFanAsPolygon(fan: Vector3Dd[], color: ColorRgb, opacity: number): void {
        if (fan.length >= 3) {
            this.addPolygon(fan, color, opacity);
        }
    }

    /**
    Adds a list of independent triangles (3 vertices each).
    */
    public addTriangles(triangles: Vector3Dd[], color: ColorRgb, opacity: number): void {
        for (let i = 0; i + 2 < triangles.length; i += 3) {
            this.addPolygon([triangles[i]!, triangles[i + 1]!, triangles[i + 2]!], color, opacity);
        }
    }

    //= Lines and points ==================================================

    /**
    Adds a segment.
    @param depthBias added to its depth (negative is towards the viewer)
    */
    public addSegment(p0: Vector3Dd, p1: Vector3Dd, color: ColorRgb, lineWidth: number, depthBias: number): void {
        const clipped = HomogeneousPolygonClipper.clipSegment(
            this.projection.multiply(new Vector4Dd(p0)),
            this.projection.multiply(new Vector4Dd(p1)),
        );
        if (clipped === null) {
            return;
        }
        const a = clipped[0]!.dividedByW();
        const b = clipped[1]!.dividedByW();
        this.gizmo2DDrawListRef.addLine(
            this.toPixelX(a.x()),
            this.toPixelY(a.y()),
            this.toPixelX(b.x()),
            this.toPixelY(b.y()),
            (a.z() + b.z()) / 2 + depthBias,
            color,
            lineWidth,
        );
    }

    /**
    @param p point in world space
    @return its pixel [x, y] in the viewport, or null if it is behind the
    camera or outside of the depth range of the view volume (it may be
    outside the sides of the viewport)
    */
    public projectPoint(p: Vector3Dd): number[] | null {
        const clip = this.projection.multiply(new Vector4Dd(p));

        if (clip.w() <= VSDK.EPSILON || clip.z() < -clip.w() || clip.z() > clip.w()) {
            return null;
        }
        const ndc = clip.dividedByW();
        return [this.toPixelX(ndc.x()), this.toPixelY(ndc.y())];
    }

    //=====================================================================

    private toPixelX(ndcX: number): number {
        return ((ndcX + 1.0) / 2.0) * this.width;
    }

    private toPixelY(ndcY: number): number {
        return ((1.0 - ndcY) / 2.0) * this.height;
    }
}
