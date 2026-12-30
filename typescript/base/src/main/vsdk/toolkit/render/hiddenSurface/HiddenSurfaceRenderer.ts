//= References:                                                             =
//= [WEIL1977] Weiler, Kevin. Atherton, Peter. "Hidden surface removal      =
//=          using polygon area sorting". SIGGRAPH proceedings, 1977.       =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

// Java classes
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { Collections } from "../../../../java/util/Collections.js";
import { Double } from "../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../java/lang/Math.js";

// VitralSDK classes
import { VSDK } from "../../common/VSDK.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Vector4Dd } from "../../mathCore/linealAlgebra/Vector4Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import { Geometry } from "../../environment/geometry/Geometry.js";
import type { Vertex2D } from "../../environment/geometry/element/Vertex2D.js";
import { WeilerAthertonPolygonClipper } from "../../environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.js";
import { InfinitePlane } from "../../environment/geometry/surface/InfinitePlane.js";
import { Polygon2D } from "../../environment/geometry/surface/polygon/Polygon2D.js";
import { _Polygon2DContour } from "../../environment/geometry/surface/polygon/_Polygon2DContour.js";
import { PolyhedralBoundedSolid } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidFace } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { DirectionalLight } from "../../environment/light/DirectionalLight.js";
import type { Light } from "../../environment/light/Light.js";
import type { SimpleBody } from "../../environment/scene/SimpleBody.js";
import { RenderingElement } from "../RenderingElement.js";

/**
An area of the x-y plane of the viewing space (a polygon with holes, maybe
with several main contours), with the measures used to sort and to clip it.

Package-private in Java (`class _WeilerAthertonArea` at the top of
`HiddenSurfaceRenderer.java`); exported from this module only so that the
symbol stays traceable, and not re-exported by the package barrel.
*/
export class _WeilerAthertonArea extends RenderingElement {
    /// OWN: part of this object; released with it
    private readonly polygon: Polygon2D;
    private readonly minX: number;
    private readonly minY: number;
    private readonly maxX: number;
    private readonly maxY: number;
    /// Area enclosed (holes discounted)
    private readonly area: number;
    /// Length of all the contours
    private readonly perimeter: number;

    /// OWN: `polygon`: ownership passes to this area; released with it
    public constructor(polygon: Polygon2D) {
        super();
        const box: number[] = HiddenSurfaceRenderer.boundingBox(polygon);
        this.polygon = polygon;
        this.minX = box[0]!;
        this.minY = box[1]!;
        this.maxX = box[2]!;
        this.maxY = box[3]!;
        this.area = HiddenSurfaceRenderer.enclosedArea(polygon);
        this.perimeter = HiddenSurfaceRenderer.perimeter(polygon);
    }

    /// BORROW: `otherRef`: valid during the call
    public overlapsBox(otherRef: _WeilerAthertonArea): boolean {
        return (
            this.maxX >= otherRef.minX &&
            this.minX <= otherRef.maxX &&
            this.maxY >= otherRef.minY &&
            this.minY <= otherRef.maxY
        );
    }

    /// BORROW (return): attribute `polygon`
    public getPolygon(): Polygon2D {
        return this.polygon;
    }

    public getMinX(): number {
        return this.minX;
    }

    public getMinY(): number {
        return this.minY;
    }

    public getMaxX(): number {
        return this.maxX;
    }

    public getMaxY(): number {
        return this.maxY;
    }

    public getArea(): number {
        return this.area;
    }

    public getPerimeter(): number {
        return this.perimeter;
    }
}

/**
Original copy of an input polygon of [WEIL1977]: a front face of a solid,
transformed and clipped to the viewing space, with its plane in that space.
As noted in [WEIL1977].216, the clip template is always this copy of the
original polygon, not the pieces left of it after previous clips.

Package-private in Java; exported only for traceability.
*/
export class _WeilerAthertonSourcePolygon extends RenderingElement {
    /// Area of the polygon on the x-y plane of the viewing space
    /// ARENA: area made by the renderer; released with it
    private templateRef: _WeilerAthertonArea = null as unknown as _WeilerAthertonArea;
    /// Plane of the polygon in the viewing space, as depth =
    /// depthSlopeX * x + depthSlopeY * y + depthOffset,
    /// where a smaller depth is closer to the observer
    private depthSlopeX = 0.0;
    private depthSlopeY = 0.0;
    private depthOffset = 0.0;
    /// Key of the preliminary depth sort: the nearest depth of the polygon
    private nearestDepth = 0.0;
    /// BORROW: body of the scene of the caller; must outlive this object
    private bodyRef: SimpleBody | null = null;
    /// ARENA: face of the B-rep solid of its body; released with the solid
    private faceRef: _PolyhedralBoundedSolidFace | null = null;
    /// ARENA: plane made by the renderer; released with it
    private worldPlaneRef: InfinitePlane | null = null;
    /// False if the near, far or window clips of the view removed part of
    /// the face
    private complete = false;
    /// Polygon of the whole view this one was clipped from by the screen
    /// subdivision (itself if it was not clipped)
    /// ARENA: source made by the renderer; released with it
    private originalRef: _WeilerAthertonSourcePolygon = this;

    public depthAt(x: number, y: number): number {
        return this.depthSlopeX * x + this.depthSlopeY * y + this.depthOffset;
    }

    /// ARENA (return): attribute `templateRef`
    public getTemplate(): _WeilerAthertonArea {
        return this.templateRef;
    }

    /// ARENA: `valueRef`: kept in attribute `templateRef`
    public setTemplate(valueRef: _WeilerAthertonArea): void {
        this.templateRef = valueRef;
    }

    public getDepthSlopeX(): number {
        return this.depthSlopeX;
    }

    public setDepthSlopeX(value: number): void {
        this.depthSlopeX = value;
    }

    public getDepthSlopeY(): number {
        return this.depthSlopeY;
    }

    public setDepthSlopeY(value: number): void {
        this.depthSlopeY = value;
    }

    public getDepthOffset(): number {
        return this.depthOffset;
    }

    public setDepthOffset(value: number): void {
        this.depthOffset = value;
    }

    public getNearestDepth(): number {
        return this.nearestDepth;
    }

    public setNearestDepth(value: number): void {
        this.nearestDepth = value;
    }

    /// BORROW (return): attribute `bodyRef`
    public getBody(): SimpleBody | null {
        return this.bodyRef;
    }

    /// BORROW: `valueRef`: kept in attribute `bodyRef`
    public setBody(valueRef: SimpleBody | null): void {
        this.bodyRef = valueRef;
    }

    /// ARENA (return): face of the B-rep solid of its body; released with the solid
    public getFace(): _PolyhedralBoundedSolidFace | null {
        return this.faceRef;
    }

    /// ARENA: `valueRef`: face of the B-rep solid of its body; released with the solid
    public setFace(valueRef: _PolyhedralBoundedSolidFace | null): void {
        this.faceRef = valueRef;
    }

    /// ARENA (return): plane made by the renderer; released with it
    public getWorldPlane(): InfinitePlane | null {
        return this.worldPlaneRef;
    }

    /// ARENA: `valueRef`: plane made by the renderer; released with it
    public setWorldPlane(valueRef: InfinitePlane | null): void {
        this.worldPlaneRef = valueRef;
    }

    public isComplete(): boolean {
        return this.complete;
    }

    public setComplete(value: boolean): void {
        this.complete = value;
    }

    /// ARENA (return): source made by the renderer; released with it
    public getOriginal(): _WeilerAthertonSourcePolygon {
        return this.originalRef;
    }

    /// ARENA: `valueRef`: source made by the renderer; released with it
    public setOriginal(valueRef: _WeilerAthertonSourcePolygon): void {
        this.originalRef = valueRef;
    }
}

/**
Part of a `_WeilerAthertonSourcePolygon` left by the x-y clips: the
elements of the inside and outside lists of [WEIL1977].216, figure 2.

Package-private in Java; exported only for traceability.
*/
export class _WeilerAthertonPiece extends RenderingElement {
    /// ARENA: area made by the renderer; released with it
    private readonly areaRef: _WeilerAthertonArea;
    /// ARENA: source made by the renderer; released with it
    private readonly sourceRef: _WeilerAthertonSourcePolygon;

    /// ARENA: `inAreaRef`: area made by the renderer; released with it
    /// ARENA: `inSourceRef`: source made by the renderer; released with it
    public constructor(inAreaRef: _WeilerAthertonArea, inSourceRef: _WeilerAthertonSourcePolygon) {
        super();
        this.areaRef = inAreaRef;
        this.sourceRef = inSourceRef;
    }

    /// ARENA (return): area made by the renderer; released with it
    public getArea(): _WeilerAthertonArea {
        return this.areaRef;
    }

    /// ARENA (return): source made by the renderer; released with it
    public getSource(): _WeilerAthertonSourcePolygon {
        return this.sourceRef;
    }
}

/**
Areas of a face of a solid reached by a light (the "surface detail of a
lighter shade" of [WEIL1977].218), in world coordinates: the visible
polygons of a view from the light, transformed back to the plane of their
source face.

Package-private in Java; exported only for traceability.
*/
export class _WeilerAthertonLitFace extends RenderingElement {
    /// The whole face is visible from the light
    private whole = false;
    /// Otherwise, the lit regions: each one a list of contours (main
    /// contours and holes), each contour a list of points
    private readonly regions: ArrayList<ArrayList<ArrayList<Vector3Dd>>> = new ArrayList<
        ArrayList<ArrayList<Vector3Dd>>
    >();

    public isWhole(): boolean {
        return this.whole;
    }

    public setWhole(value: boolean): void {
        this.whole = value;
    }

    public getRegions(): ArrayList<ArrayList<ArrayList<Vector3Dd>>> {
        return this.regions;
    }
}

/**
Uniform grid over the edges of a polygon, telling quickly whether a point is
near its border: the verification of the clips tests it at a number of
points that grows with the number of vertices.

Package-private in Java; exported only for traceability.
*/
export class _WeilerAthertonEdgeGrid extends RenderingElement {
    private readonly tolerance: number;
    private readonly minX: number;
    private readonly minY: number;
    private readonly cellWidth: number;
    private readonly cellHeight: number;
    private readonly columns: number;
    private readonly rows: number;
    /// For each cell, the edges {ax, ay, bx, by} near it
    private readonly cells: ArrayList<ArrayList<number[]> | null>;

    /// BORROW: `polygonRef`: valid during the call
    public constructor(polygonRef: Polygon2D, tolerance: number) {
        super();
        const box: number[] = HiddenSurfaceRenderer.boundingBox(polygonRef);
        let edges = 0;

        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            edges += loopRef.getVertices().length;
        }
        this.tolerance = tolerance;
        this.minX = box[0]! - tolerance;
        this.minY = box[1]! - tolerance;
        const side: number = Math.max(1, Math.trunc(Math.sqrt(edges)));
        this.columns = side;
        this.rows = side;
        this.cellWidth = Math.max((box[2]! + tolerance - this.minX) / this.columns, Double.MIN_NORMAL);
        this.cellHeight = Math.max((box[3]! + tolerance - this.minY) / this.rows, Double.MIN_NORMAL);
        this.cells = new ArrayList<ArrayList<number[]> | null>(this.columns * this.rows);
        for (let i = 0; i < this.columns * this.rows; i++) {
            this.cells.add(null);
        }
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            const n: number = loopRef.getVertices().length;
            for (let i = 0; i < n; i++) {
                const a: Vertex2D = loopRef.getVertices()[i]!;
                const b: Vertex2D = loopRef.getVertices()[(i + 1) % n]!;
                const edge: number[] = [a.getX(), a.getY(), b.getX(), b.getY()];
                const c0: number = this.column(Math.min(a.getX(), b.getX()) - tolerance);
                const c1: number = this.column(Math.max(a.getX(), b.getX()) + tolerance);
                const r0: number = this.row(Math.min(a.getY(), b.getY()) - tolerance);
                const r1: number = this.row(Math.max(a.getY(), b.getY()) + tolerance);
                for (let r = r0; r <= r1; r++) {
                    for (let c = c0; c <= c1; c++) {
                        let cell: ArrayList<number[]> | null = this.cells.get(r * this.columns + c);
                        if (cell === null) {
                            cell = new ArrayList<number[]>();
                            this.cells.set(r * this.columns + c, cell);
                        }
                        cell.add(edge);
                    }
                }
            }
        }
    }

    private column(x: number): number {
        return Math.max(0, Math.min(this.columns - 1, Math.trunc((x - this.minX) / this.cellWidth)));
    }

    private row(y: number): number {
        return Math.max(0, Math.min(this.rows - 1, Math.trunc((y - this.minY) / this.cellHeight)));
    }

    /**
    @return true if the point is at a distance from the border of the
    polygon not greater than the tolerance
    */
    public isNearBorder(x: number, y: number): boolean {
        if (
            x < this.minX ||
            y < this.minY ||
            x > this.minX + this.columns * this.cellWidth ||
            y > this.minY + this.rows * this.cellHeight
        ) {
            return false;
        }
        const cell: ArrayList<number[]> | null = this.cells.get(this.row(y) * this.columns + this.column(x));
        if (cell === null) {
            return false;
        }
        const tolerance2: number = this.tolerance * this.tolerance;
        for (const e of cell) {
            const dx: number = e[2]! - e[0]!;
            const dy: number = e[3]! - e[1]!;
            const length2: number = dx * dx + dy * dy;
            const t: number =
                length2 > 0.0 ? Math.max(0.0, Math.min(1.0, ((x - e[0]!) * dx + (y - e[1]!) * dy) / length2)) : 0.0;
            const ex: number = e[0]! + t * dx - x;
            const ey: number = e[1]! + t * dy - y;
            if (ex * ex + ey * ey <= tolerance2) {
                return true;
            }
        }
        return false;
    }
}

/**
Part of a visible area of a face, with the lights that reach it.

Package-private in Java; exported only for traceability.
*/
export class _WeilerAthertonShadedPart extends RenderingElement {
    /// ARENA: area made by the renderer; released with it
    private readonly areaRef: _WeilerAthertonArea;
    /// BORROW: lights of the scene of the caller
    private readonly lights: ArrayList<Light>;

    /// ARENA: `areaRef`: area made by the renderer; released with it
    public constructor(areaRef: _WeilerAthertonArea, lights: ArrayList<Light>) {
        super();
        this.areaRef = areaRef;
        this.lights = lights;
    }

    /// ARENA (return): area made by the renderer; released with it
    public getArea(): _WeilerAthertonArea {
        return this.areaRef;
    }

    public getLights(): ArrayList<Light> {
        return this.lights;
    }
}

/**
This class implements the hidden surface removal algorithm by polygon area
sorting of Weiler and Atherton [WEIL1977]: the hidden surface problem is
solved in polygon shaped windows of the image, taken from the input
polygons themselves, using the general 2D polygon clipper of the same paper
(`WeilerAthertonPolygonClipper`), which clips a concave polygon with holes
to the area of another concave polygon with holes.

The input are the faces of a set of `PolyhedralBoundedSolid`s. As required
by [WEIL1977].214, they are first transformed to the viewing space, where
the X and Y axes are parallel to the display surface and Z is parallel to
the line of sight: here, the normalized device coordinates of the camera
(with x and y scaled by `SCALE`), after clipping in homogeneous coordinates
[FOLE1992].6 against the near and far planes. The projective
transformation keeps planes as planes, so each face keeps a planar depth
function over its x-y area, and the depth of any point given by the 2D
clipper (that only computes x and y) is recovered from the plane of its
source face ("depth information can be preserved in all output",
[WEIL1977].217). The faces facing away from the observer are removed
beforehand (the "backplane removal" of [WEIL1977].221), and the faces are
clipped to the window of the view (the "viewbox clipping") with the same 2D
clipper.

The four steps of [WEIL1977].215 follow:
  a) A preliminary rough depth sort, by the nearest depth of each polygon.
  b) An x-y polygon area sort to the area of the currently most forward
     polygon: the remaining polygons are clipped to it, giving an inside
     list and an outside list (figure 2).
  c) A depth sort by removal of the polygons of the inside list located
     behind the current clip polygon.
  d) A conclusive depth sort by recursive subdivision when a polygon of the
     inside list is in front of the clip polygon, using it (its original
     copy) as the clip polygon and the inside list as input (figure 3). A
     stack of the polygons used as clip polygons detects the cyclic overlap
     (figure 4a), where no additional recursion is needed. Then the inside
     list is output and the process repeats with the outside list.

The output never overlaps on the x-y plane, as each visible area had all
the polygons behind it removed, so it solves the hidden lines as well as the
hidden surfaces [WEIL1977].215.

As the number of sorting steps can grow exponentially with the number of
polygons, the view is first divided by the screen subdivision of
[WEIL1977].219 in windows with a bounded number of polygons, each one solved
separately (see `solveWindow`). Visible areas of a face crossing several
windows are output in several pieces.

Two additions to [WEIL1977] make it usable with the solids of a scene:
  - Polygons that penetrate each other are not considered by [WEIL1977]
    (between two polygons in a window, one is entirely in front of the
    other). As solids of a scene may intersect, a piece of the inside list
    that lies in front of the clip polygon in part, and behind it in the
    other part, is divided by the projection of the intersection line of
    both planes (where their depth functions are equal), and only its front
    part is kept, so the steps c) and d) work as in [WEIL1977] with it.
  - The pieces have most of their vertices on the borders of previous clip
    polygons, the degenerate case of the clipper where "care is taken in
    placement of intersections where the subject and clip polygon contours
    are identical" [WEIL1977].218. Each clip is verified (the inside and
    outside areas must add up to the area of the subject, and sample points
    of the polygons must fall in the right part) and, if it fails, it is
    repeated with the clip polygon moved a distance far under the size of a
    pixel, which turns the degenerate contacts into regular ones. The strips
    thinner than `SLIVER_WIDTH` that such moves can leave are discarded. If
    every attempt fails, a convex clip polygon (the faces of boxes and the
    facets of spheres, the half planes of the penetrations) is solved by the
    half planes of its edges, as the Sutherland-Hodgman clipper that
    [WEIL1977].217 cites, and a concave one by the half planes of the convex
    trapezoids it is decomposed in.

Shadows are cast as in [WEIL1977].218 ("Shadowing"), taking advantage of the
output having the same form as the input: a hidden surface removed view of
the scene is produced from the position of each light, and its visible
polygons, transformed back to the original space, are the lit areas of their
source faces (surface detail of a lighter shade, [WEIL1977].219). Then the
hidden surface removed view from the observer is produced, and each visible
area is clipped with the same polygon clipper to the lit areas of its face,
for each light, so its parts know which lights reach them. A point light is
seen with one perspective view enclosing the scene or, if it is among the
solids, with the six views of the faces of a cube around it (slightly
overlapped); a directional light with an orthogonal view along its
direction. Ambient lights cast no
shadows.

Port of `vsdk.toolkit.render.hiddenSurface.HiddenSurfaceRenderer`, method by
method. Java's `IdentityHashMap`s are JavaScript `Map`s (keyed by object
identity), Java's `double[]` are `number[]`, the overloads of `signedArea`
and `perimeter` are one method each dispatching on the argument type, and
the package-private static helpers are public. Java's public nested class
`VisiblePolygon` is a member of the `HiddenSurfaceRenderer` namespace below.
*/
export class HiddenSurfaceRenderer extends RenderingElement {
    /// Units of the viewing space for each unit of the normalized device
    /// coordinates: the tolerances of the 2D clipper are absolute (1e-4), so
    /// with this scale they are around 1e-5 pixels of a usual view
    private static readonly SCALE = 1.0e4;
    /// Tolerance to compare depths in the viewing space (normalized device
    /// coordinates, from -1 to 1)
    private static readonly DEPTH_EPSILON = 1.0e-10;
    /// Areas (in square units of the viewing space) under this are degenerate
    private static readonly AREA_EPSILON = 1.0e-6;
    /// Contours thinner than this (area over half perimeter, in units of the
    /// viewing space) are degenerate strips
    private static readonly SLIVER_WIDTH = 1.0e-3;
    /// Distance the clip polygon is moved in the first retry of a failed
    /// clip, in units of the viewing space; it grows in each retry
    private static readonly RETRY_SHIFT = 1.0e-2;
    private static readonly MAXIMUM_RETRIES = 6;
    /// Most polygons solved together in a window of the screen subdivision
    private static readonly MAXIMUM_POLYGONS_PER_WINDOW = 32;
    /// Deepest level of the screen subdivision (4^8 windows at most)
    private static readonly MAXIMUM_SUBDIVISION_DEPTH = 8;
    /// Edges shorter than this (in units of the viewing space) are ignored by
    /// the clips by half planes
    private static readonly MINIMUM_EDGE_LENGTH = 1.0e-6;

    private static readonly BEHIND = 0;
    private static readonly IN_FRONT = 1;
    private static readonly PENETRATING = 2;

    /// Relative margin of the views from the lights around the scene
    private static readonly LIGHT_VIEW_MARGIN = 1.05;
    /// Largest half angle (radians) of the scene seen from a point light
    /// covered with one view; beyond it, six views of a cube are used
    private static readonly MAXIMUM_LIGHT_HALF_ANGLE = JavaMath.toRadians(55.0);
    /// Degrees added to the field of view of the six views of a cube
    private static readonly CUBE_VIEW_OVERLAP = 2.0;
    /// Size (in pixels) of the views from the lights: only their aspect
    /// ratio matters
    private static readonly LIGHT_VIEW_SIZE = 256;

    private readonly clipper: WeilerAthertonPolygonClipper;
    /// ARENA: source made by the renderer; released with it
    private readonly clipStack: ArrayList<_WeilerAthertonSourcePolygon>;
    /// Visible polygons, in the viewing space
    /// ARENA: piece made by the renderer; released with it
    private readonly output: ArrayList<_WeilerAthertonPiece>;

    private constructor() {
        super();
        this.clipper = new WeilerAthertonPolygonClipper();
        this.clipStack = new ArrayList<_WeilerAthertonSourcePolygon>();
        this.output = new ArrayList<_WeilerAthertonPiece>();
    }

    /**
    Solves the visible surfaces of a set of solids seen from a camera.
    @param solids bodies whose geometry is a `PolyhedralBoundedSolid` (other
    bodies are ignored)
    @param camera camera of the view; its viewport size must be already
    updated (it gives the aspect ratio)
    @return the visible areas of the faces of the solids, which do not
    overlap each other on the view
    */
    public static executeWeilerAthertonAlgorithm(
        solids: ArrayList<SimpleBody> | readonly SimpleBody[],
        camera: Camera,
    ): ArrayList<HiddenSurfaceRenderer.VisiblePolygon>;
    /**
    Solves the visible surfaces of a set of solids seen from a camera, with
    the shadows cast by a set of lights, as in [WEIL1977].218 (see the class
    documentation).
    @param solids bodies whose geometry is a `PolyhedralBoundedSolid` (other
    bodies are ignored, and cast no shadows)
    @param camera camera of the view; its viewport size must be already
    updated (it gives the aspect ratio)
    @param lights lights of the scene
    @return the visible areas of the faces of the solids, which do not
    overlap each other on the view, each one with the lights that reach it
    */
    public static executeWeilerAthertonAlgorithm(
        solids: ArrayList<SimpleBody> | readonly SimpleBody[],
        camera: Camera,
        lights: ArrayList<Light> | readonly Light[],
    ): ArrayList<HiddenSurfaceRenderer.VisiblePolygon>;
    public static executeWeilerAthertonAlgorithm(
        solids: ArrayList<SimpleBody> | readonly SimpleBody[],
        camera: Camera,
        lights?: ArrayList<Light> | readonly Light[],
    ): ArrayList<HiddenSurfaceRenderer.VisiblePolygon> {
        if (lights === undefined) {
            /// OWN: released at the end of this function
            const renderer: HiddenSurfaceRenderer = HiddenSurfaceRenderer.solve(solids, camera);
            const visible = new ArrayList<HiddenSurfaceRenderer.VisiblePolygon>();

            /// BORROW: element of `renderer.output`; valid in this function
            for (const pieceRef of renderer.output) {
                visible.add(
                    new HiddenSurfaceRenderer.VisiblePolygon(
                        HiddenSurfaceRenderer.toNormalizedDeviceCoordinates(pieceRef.getArea().getPolygon()),
                        pieceRef.getSource(),
                        null,
                    ),
                );
            }
            return visible;
        }

        /// OWN: released at the end of this function
        const renderer: HiddenSurfaceRenderer = HiddenSurfaceRenderer.solve(solids, camera);
        const ambientLights = new ArrayList<Light>();
        const castingLights = new ArrayList<Light>();
        const litFaces = new ArrayList<Map<SimpleBody, Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace>>>();
        const bounds: number[] | null = HiddenSurfaceRenderer.boundingSphere(solids);
        const projection: Matrix4x4d = camera.calculateProjectionMatrix();
        const visible = new ArrayList<HiddenSurfaceRenderer.VisiblePolygon>();

        // First pass: hidden surface removed views from the lights
        /// BORROW: element of `lights`; valid in this function
        for (const lightRef of lights) {
            if (lightRef.isAmbient()) {
                ambientLights.add(lightRef);
            } else if (bounds !== null) {
                castingLights.add(lightRef);
                litFaces.add(HiddenSurfaceRenderer.litFacesFromLight(solids, lightRef, bounds));
            }
        }

        // Second pass: the visible areas from the observer, divided by the
        // lit areas of their faces
        /// BORROW: element of `renderer.output`; valid in this function
        for (const pieceRef of renderer.output) {
            let parts = new ArrayList<_WeilerAthertonShadedPart>();
            parts.add(new _WeilerAthertonShadedPart(pieceRef.getArea(), new ArrayList<Light>(ambientLights)));
            for (let k = 0; k < castingLights.size(); k++) {
                /// BORROW: element of `litFaces .get(k)`; valid in this function
                const facesRef: Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace> | undefined = litFaces
                    .get(k)
                    .get(pieceRef.getSource().getBody()!);
                /// BORROW: element of `facesRef`; valid in this function
                const litRef: _WeilerAthertonLitFace | null =
                    facesRef !== undefined ? (facesRef.get(pieceRef.getSource().getFace()!) ?? null) : null;
                if (litRef !== null) {
                    parts = renderer.divideByLitArea(parts, litRef, castingLights.get(k), projection);
                }
            }
            for (const part of parts) {
                visible.add(
                    new HiddenSurfaceRenderer.VisiblePolygon(
                        HiddenSurfaceRenderer.toNormalizedDeviceCoordinates(part.getArea().getPolygon()),
                        pieceRef.getSource(),
                        part.getLights(),
                    ),
                );
            }
        }
        return visible;
    }

    /**
    Runs the hidden surface removal of [WEIL1977] for a view.
    @return the renderer, with the visible polygons in its output
    */
    /// OWN (return): new object; the caller owns it
    private static solve(solids: ArrayList<SimpleBody> | readonly SimpleBody[], camera: Camera): HiddenSurfaceRenderer {
        /// OWN: returned to the caller
        const renderer = new HiddenSurfaceRenderer();

        renderer.solveWindow(
            -HiddenSurfaceRenderer.SCALE,
            -HiddenSurfaceRenderer.SCALE,
            HiddenSurfaceRenderer.SCALE,
            HiddenSurfaceRenderer.SCALE,
            renderer.buildInputPolygons(solids, camera),
            0,
        );
        return renderer;
    }

    //= Screen subdivision ================================================

    /**
    Screen subdivision of [WEIL1977].219: "by taking the approach of a
    Warnock style screen area subdivision, the image can be divided into
    areas each containing a specified maximum number of polygons", each one
    processed separately by the hidden surface removal. This bounds the
    exponential growth of the number of sorting steps with the number of
    polygons, so the whole process becomes almost linear (the subdivision
    itself grows as n log n).

    A window with more than `MAXIMUM_POLYGONS_PER_WINDOW` polygons is divided
    in four quadrants, and the polygons are clipped to each of them (to a
    convex window, by its half planes). The division stops at
    `MAXIMUM_SUBDIVISION_DEPTH` levels, and also in a quadrant where it did
    not reduce the number of polygons (all of them cover it, as a floor seen
    from above).
    @param sources the polygons of the window, clipped to it
    @param depth level of the window in the subdivision
    */
    private solveWindow(
        minX: number,
        minY: number,
        maxX: number,
        maxY: number,
        sources: ArrayList<_WeilerAthertonSourcePolygon>,
        depth: number,
    ): void {
        if (
            sources.size() <= HiddenSurfaceRenderer.MAXIMUM_POLYGONS_PER_WINDOW ||
            depth >= HiddenSurfaceRenderer.MAXIMUM_SUBDIVISION_DEPTH
        ) {
            this.solveArea(sources);
            return;
        }
        const middleX: number = (minX + maxX) / 2.0;
        const middleY: number = (minY + maxY) / 2.0;
        const quadrants: number[][] = [
            [minX, minY, middleX, middleY],
            [middleX, minY, maxX, middleY],
            [minX, middleY, middleX, maxY],
            [middleX, middleY, maxX, maxY],
        ];
        /// BORROW: element of `quadrants`; valid in this function
        for (const qRef of quadrants) {
            const inside = new ArrayList<_WeilerAthertonSourcePolygon>();
            /// BORROW: element of `sources`; valid in this function
            for (const sourceRef of sources) {
                /// ARENA: source made by the renderer; released with it
                const clippedRef: _WeilerAthertonSourcePolygon | null = HiddenSurfaceRenderer.clippedToWindow(
                    sourceRef,
                    qRef[0]!,
                    qRef[1]!,
                    qRef[2]!,
                    qRef[3]!,
                );
                if (clippedRef !== null) {
                    inside.add(clippedRef);
                }
            }
            if (inside.size() < sources.size()) {
                this.solveWindow(qRef[0]!, qRef[1]!, qRef[2]!, qRef[3]!, inside, depth + 1);
            } else {
                this.solveArea(inside);
            }
        }
    }

    /**
    @return the part of a polygon inside a window (the same polygon if it is
    entirely inside), or null if no part is inside
    */
    /// ARENA: `sourceRef`: source made by the renderer; released with it
    /// ARENA (return): source made by the renderer, or null; released with it
    private static clippedToWindow(
        sourceRef: _WeilerAthertonSourcePolygon,
        minX: number,
        minY: number,
        maxX: number,
        maxY: number,
    ): _WeilerAthertonSourcePolygon | null {
        /// ARENA: result of `_WeilerAthertonSourcePolygon.getTemplate`; valid in this function
        const templateRef: _WeilerAthertonArea = sourceRef.getTemplate();

        if (
            templateRef.getMaxX() <= minX ||
            templateRef.getMinX() >= maxX ||
            templateRef.getMaxY() <= minY ||
            templateRef.getMinY() >= maxY
        ) {
            return null;
        }
        if (
            templateRef.getMinX() >= minX &&
            templateRef.getMaxX() <= maxX &&
            templateRef.getMinY() >= minY &&
            templateRef.getMaxY() <= maxY
        ) {
            return sourceRef;
        }
        /// OWN: released at the end of this function
        let polygon: Polygon2D | null = HiddenSurfaceRenderer.clipByHalfPlane(
            templateRef.getPolygon(),
            1.0,
            0.0,
            -minX,
        );
        if (polygon !== null) {
            polygon = HiddenSurfaceRenderer.clipByHalfPlane(polygon, -1.0, 0.0, maxX);
        }
        if (polygon !== null) {
            polygon = HiddenSurfaceRenderer.clipByHalfPlane(polygon, 0.0, 1.0, -minY);
        }
        if (polygon !== null) {
            polygon = HiddenSurfaceRenderer.clipByHalfPlane(polygon, 0.0, -1.0, maxY);
        }
        const parts = new ArrayList<_WeilerAthertonArea>();
        HiddenSurfaceRenderer.addWithoutSlivers(parts, polygon);
        if (parts.isEmpty()) {
            return null;
        }

        /// ARENA: source made by the renderer; released with it
        const clippedRef = new _WeilerAthertonSourcePolygon();
        clippedRef.setTemplate(HiddenSurfaceRenderer.merged(parts));
        clippedRef.setDepthSlopeX(sourceRef.getDepthSlopeX());
        clippedRef.setDepthSlopeY(sourceRef.getDepthSlopeY());
        clippedRef.setDepthOffset(sourceRef.getDepthOffset());
        clippedRef.setBody(sourceRef.getBody());
        clippedRef.setFace(sourceRef.getFace());
        clippedRef.setWorldPlane(sourceRef.getWorldPlane());
        clippedRef.setComplete(false);
        clippedRef.setOriginal(sourceRef.getOriginal());
        clippedRef.setNearestDepth(Double.MAX_VALUE);
        /// BORROW: element of `clippedRef.getTemplate().getPolygon().getLoops()`; valid in this function
        for (const loopRef of clippedRef.getTemplate().getPolygon().getLoops()) {
            for (const v of loopRef.getVertices()) {
                clippedRef.setNearestDepth(
                    Math.min(clippedRef.getNearestDepth(), clippedRef.depthAt(v.getX(), v.getY())),
                );
            }
        }
        return clippedRef;
    }

    /**
    Hidden surface removal of the polygons of a window, as in
    [WEIL1977].215-216.
    */
    private solveArea(sources: ArrayList<_WeilerAthertonSourcePolygon>): void {
        let polygonList: ArrayList<_WeilerAthertonPiece>;
        let i: number;

        sources = new ArrayList<_WeilerAthertonSourcePolygon>(sources);

        // Step a) of [WEIL1977].215: preliminary rough depth sort, from the
        // polygons closest to the observer to those furthest away
        Collections.sort(sources, {
            compare: (p: _WeilerAthertonSourcePolygon, q: _WeilerAthertonSourcePolygon): number =>
                Double.compare(p.getNearestDepth(), q.getNearestDepth()),
        });

        polygonList = new ArrayList<_WeilerAthertonPiece>();
        for (i = 0; i < sources.size(); i++) {
            polygonList.add(new _WeilerAthertonPiece(sources.get(i).getTemplate(), sources.get(i)));
        }

        // [WEIL1977].216: the process is continued until the outside list
        // is exhausted
        while (!polygonList.isEmpty()) {
            polygonList = this.subdivide(polygonList.get(0).getSource(), polygonList);
        }
    }

    //= Shadows ===========================================================

    /**
    Shadowing pass of [WEIL1977].218 for one light: "a hidden surface removed
    view of a scene from the position of the light source", whose visible
    polygons are "transformed back to the original space" as the lit areas
    of their source faces.
    @param boundsRef bounding sphere of the solids, as {x, y, z, radius}
    @return the lit areas of the faces reached by the light, by body and face
    */
    /// BORROW: `lightRef`, `boundsRef`: valid during the call
    private static litFacesFromLight(
        solids: ArrayList<SimpleBody> | readonly SimpleBody[],
        lightRef: Light,
        boundsRef: number[],
    ): Map<SimpleBody, Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace>> {
        const lit = new Map<SimpleBody, Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace>>();

        // A light inside a solid sees only its inner side, the back of its
        // faces: it reaches nothing outside of it
        if (
            !(lightRef instanceof DirectionalLight) &&
            HiddenSurfaceRenderer.isInsideASolid(solids, lightRef.getPosition())
        ) {
            return lit;
        }
        for (const camera of HiddenSurfaceRenderer.lightCameras(lightRef, boundsRef)) {
            /// OWN: released at the end of this function
            const renderer: HiddenSurfaceRenderer = HiddenSurfaceRenderer.solve(solids, camera);
            const inverse: Matrix4x4d = camera.calculateProjectionMatrix().inverse();
            const visibleAreas = new Map<_WeilerAthertonSourcePolygon, number[]>();

            // The visible areas of a face, added over the windows of the
            // screen subdivision
            /// BORROW: element of `renderer.output`; valid in this function
            for (const pieceRef of renderer.output) {
                /// BORROW: result of `HashMap.get`; valid in this function
                let sumRef: number[] | undefined = visibleAreas.get(pieceRef.getSource().getOriginal());
                if (sumRef === undefined) {
                    sumRef = [0.0];
                    visibleAreas.set(pieceRef.getSource().getOriginal(), sumRef);
                }
                sumRef[0] = sumRef[0]! + pieceRef.getArea().getArea();
            }
            /// BORROW: element of `renderer.output`; valid in this function
            for (const pieceRef of renderer.output) {
                /// BORROW: result of `_WeilerAthertonPiece.getSource`; valid in this function
                const sourceRef: _WeilerAthertonSourcePolygon = pieceRef.getSource();
                /// BORROW: result of `HashMap.get`; valid in this function
                let facesRef: Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace> | undefined = lit.get(
                    sourceRef.getBody()!,
                );
                if (facesRef === undefined) {
                    facesRef = new Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace>();
                    lit.set(sourceRef.getBody()!, facesRef);
                }
                /// BORROW: result of `HashMap.get`; valid in this function
                let litFaceRef: _WeilerAthertonLitFace | undefined = facesRef.get(sourceRef.getFace()!);
                if (litFaceRef === undefined) {
                    litFaceRef = new _WeilerAthertonLitFace();
                    facesRef.set(sourceRef.getFace()!, litFaceRef);
                }
                if (litFaceRef.isWhole()) {
                    continue;
                }
                // A face entirely in the view and not hidden at all is lit
                // whole: its visible pieces add up to its area (but for the
                // slivers the screen subdivision may discard)
                /// BORROW: result of `_WeilerAthertonSourcePolygon.getOriginal`; valid in this function
                const originalRef: _WeilerAthertonSourcePolygon = sourceRef.getOriginal();
                if (
                    originalRef.isComplete() &&
                    visibleAreas.get(originalRef)![0]! >=
                        originalRef.getTemplate().getArea() * (1.0 - 1.0e-9) -
                            HiddenSurfaceRenderer.AREA_EPSILON -
                            HiddenSurfaceRenderer.SLIVER_WIDTH * originalRef.getTemplate().getPerimeter()
                ) {
                    litFaceRef.setWhole(true);
                    litFaceRef.getRegions().clear();
                    continue;
                }
                const region = new ArrayList<ArrayList<Vector3Dd>>();
                /// BORROW: element of `pieceRef.getArea().getPolygon().getLoops()`; valid in this function
                for (const loopRef of pieceRef.getArea().getPolygon().getLoops()) {
                    const contour = new ArrayList<Vector3Dd>();
                    for (const v of loopRef.getVertices()) {
                        const p: Vector3Dd | null = HiddenSurfaceRenderer.unprojectToPlane(
                            inverse,
                            v.getX() / HiddenSurfaceRenderer.SCALE,
                            v.getY() / HiddenSurfaceRenderer.SCALE,
                            sourceRef.getWorldPlane()!,
                        );
                        if (p !== null) {
                            contour.add(p);
                        }
                    }
                    if (contour.size() >= 3) {
                        region.add(contour);
                    }
                }
                if (!region.isEmpty()) {
                    litFaceRef.getRegions().add(region);
                }
            }
        }
        return lit;
    }

    private static isInsideASolid(solids: ArrayList<SimpleBody> | readonly SimpleBody[], p: Vector3Dd): boolean {
        /// BORROW: element of `solids`; valid in this function
        for (const bodyRef of solids) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const brepRef = bodyRef.getGeometry();
            if (
                brepRef instanceof PolyhedralBoundedSolid &&
                brepRef.doContainmentTest(bodyRef.getTransformationMatrix().inverse().multiply(p), VSDK.EPSILON) ===
                    Geometry.INSIDE
            ) {
                return true;
            }
        }
        return false;
    }

    /**
    @return the point of a plane seen at a point of the x-y plane of the
    normalized device coordinates of a view, or null if the line of sight
    is parallel to the plane
    */
    private static unprojectToPlane(
        inverseProjection: Matrix4x4d,
        x: number,
        y: number,
        plane: InfinitePlane,
    ): Vector3Dd | null {
        const a: Vector4Dd = inverseProjection.multiply(new Vector4Dd(x, y, -0.5, 1.0)).dividedByW();
        const b: Vector4Dd = inverseProjection.multiply(new Vector4Dd(x, y, 0.5, 1.0)).dividedByW();
        const p = new Vector3Dd(a.x(), a.y(), a.z());
        const direction = new Vector3Dd(b.x() - a.x(), b.y() - a.y(), b.z() - a.z());
        const n: Vector3Dd = plane.getNormal();
        const denominator: number = n.dotProduct(direction);

        if (Math.abs(denominator) <= 1.0e-300) {
            return null;
        }
        const t: number = -(n.dotProduct(p) + plane.getD()) / denominator;
        return p.add(direction.multiply(t));
    }

    /**
    Views from a light enclosing the scene: one perspective view, or the six
    views of the faces of a cube when the light is among the solids, for a
    point (or spot) light, and one orthogonal view for a directional light.
    @param boundsRef bounding sphere of the solids, as {x, y, z, radius}
    */
    /// BORROW: `lightRef`, `boundsRef`: valid during the call
    private static lightCameras(lightRef: Light, boundsRef: number[]): ArrayList<Camera> {
        const cameras = new ArrayList<Camera>();
        const center = new Vector3Dd(boundsRef[0]!, boundsRef[1]!, boundsRef[2]!);
        const radius: number = boundsRef[3]! * HiddenSurfaceRenderer.LIGHT_VIEW_MARGIN + VSDK.EPSILON;

        if (lightRef instanceof DirectionalLight) {
            // The position of a directional light is its direction
            const direction: Vector3Dd = lightRef.getPosition().normalized();
            const camera: Camera = HiddenSurfaceRenderer.lightCamera(
                center.subtract(direction.multiply(2.0 * radius)),
                direction,
            );
            camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
            camera.setOrthogonalZoom(1.0 / radius);
            camera.setNearPlaneDistance(0.5 * radius);
            camera.setFarPlaneDistance(3.5 * radius);
            camera.updateViewportResize(HiddenSurfaceRenderer.LIGHT_VIEW_SIZE, HiddenSurfaceRenderer.LIGHT_VIEW_SIZE);
            cameras.add(camera);
            return cameras;
        }

        const position: Vector3Dd = lightRef.getPosition();
        const toCenter: Vector3Dd = center.subtract(position);
        const distance: number = toCenter.length();
        if (distance > radius && Math.asin(radius / distance) <= HiddenSurfaceRenderer.MAXIMUM_LIGHT_HALF_ANGLE) {
            const camera: Camera = HiddenSurfaceRenderer.lightCamera(position, toCenter.normalized());
            camera.setFov(
                2.0 * JavaMath.toDegrees(Math.asin(radius / distance)) * HiddenSurfaceRenderer.LIGHT_VIEW_MARGIN,
            );
            camera.setNearPlaneDistance(0.5 * (distance - radius));
            camera.setFarPlaneDistance(2.0 * (distance + radius));
            cameras.add(camera);
        } else {
            const directions: Vector3Dd[] = [
                new Vector3Dd(1.0, 0.0, 0.0),
                new Vector3Dd(-1.0, 0.0, 0.0),
                new Vector3Dd(0.0, 1.0, 0.0),
                new Vector3Dd(0.0, -1.0, 0.0),
                new Vector3Dd(0.0, 0.0, 1.0),
                new Vector3Dd(0.0, 0.0, -1.0),
            ];
            // The views overlap a little, so no lit area is lost on their
            // common borders (the lit regions of a face may overlap: see
            // `divideByLitArea`)
            for (const direction of directions) {
                const camera: Camera = HiddenSurfaceRenderer.lightCamera(position, direction);
                camera.setFov(90.0 + HiddenSurfaceRenderer.CUBE_VIEW_OVERLAP);
                camera.setNearPlaneDistance(1.0e-3 * (distance + radius));
                camera.setFarPlaneDistance(2.0 * (distance + radius));
                cameras.add(camera);
            }
        }
        for (const camera of cameras) {
            camera.updateViewportResize(HiddenSurfaceRenderer.LIGHT_VIEW_SIZE, HiddenSurfaceRenderer.LIGHT_VIEW_SIZE);
        }
        return cameras;
    }

    /**
    @return a camera at a position looking along a direction
    */
    private static lightCamera(position: Vector3Dd, front: Vector3Dd): Camera {
        const camera = new Camera();
        const upHint: Vector3Dd =
            Math.abs(front.z()) < 0.9 ? new Vector3Dd(0.0, 0.0, 1.0) : new Vector3Dd(1.0, 0.0, 0.0);
        const left: Vector3Dd = upHint.crossProduct(front).normalized();
        const up: Vector3Dd = front.crossProduct(left).normalized();

        camera.setPosition(position);
        camera.setRotation(
            new Matrix4x4d()
                .withVal(0, 0, front.x())
                .withVal(0, 1, left.x())
                .withVal(0, 2, up.x())
                .withVal(1, 0, front.y())
                .withVal(1, 1, left.y())
                .withVal(1, 2, up.y())
                .withVal(2, 0, front.z())
                .withVal(2, 1, left.z())
                .withVal(2, 2, up.z()),
        );
        camera.updateViewportResize(HiddenSurfaceRenderer.LIGHT_VIEW_SIZE, HiddenSurfaceRenderer.LIGHT_VIEW_SIZE);
        return camera;
    }

    /**
    @return the bounding sphere of the vertices of the solids, as {x, y, z,
    radius}, or null if they have no vertices
    */
    private static boundingSphere(solids: ArrayList<SimpleBody> | readonly SimpleBody[]): number[] | null {
        const box: number[] = [
            Double.MAX_VALUE,
            Double.MAX_VALUE,
            Double.MAX_VALUE,
            -Double.MAX_VALUE,
            -Double.MAX_VALUE,
            -Double.MAX_VALUE,
        ];
        const points = new ArrayList<Vector3Dd>();

        /// BORROW: element of `solids`; valid in this function
        for (const bodyRef of solids) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const brepRef = bodyRef.getGeometry();
            if (!(brepRef instanceof PolyhedralBoundedSolid)) {
                continue;
            }
            const transform: Matrix4x4d = bodyRef.getTransformationMatrix();
            for (let i = 0; i < brepRef.getPolygonsList().size(); i++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const faceRef: _PolyhedralBoundedSolidFace = brepRef.getPolygonsList().get(i)!;
                for (let j = 0; j < faceRef.getBoundariesList().size(); j++) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(j) ?? null;
                    /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
                    /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                    let heRef: _PolyhedralBoundedSolidHalfEdge | null =
                        loopRef !== null ? loopRef.getBoundaryStartHalfEdge() : null;
                    /// BORROW: `heRef`; valid in this function
                    const heStartRef: _PolyhedralBoundedSolidHalfEdge | null = heRef;
                    if (heRef === null) {
                        continue;
                    }
                    do {
                        if (heRef === null || heRef.getStartingVertex() === null) {
                            break;
                        }
                        const p: Vector3Dd = transform.multiply(heRef.getStartingVertex().getPosition());
                        points.add(p);
                        box[0] = Math.min(box[0]!, p.x());
                        box[1] = Math.min(box[1]!, p.y());
                        box[2] = Math.min(box[2]!, p.z());
                        box[3] = Math.max(box[3]!, p.x());
                        box[4] = Math.max(box[4]!, p.y());
                        box[5] = Math.max(box[5]!, p.z());
                        heRef = heRef.next();
                    } while (heRef !== heStartRef);
                }
            }
        }
        if (points.isEmpty()) {
            return null;
        }
        const center = new Vector3Dd((box[0]! + box[3]!) / 2.0, (box[1]! + box[4]!) / 2.0, (box[2]! + box[5]!) / 2.0);
        let radius = 0.0;
        for (const p of points) {
            radius = Math.max(radius, p.subtract(center).length());
        }
        return [center.x(), center.y(), center.z(), radius];
    }

    /**
    Divides the parts of a visible area by the lit areas of its face for a
    light: the parts inside them get the light. The lit areas are projected
    to the viewing space of the observer and used as clip polygons.
    */
    /// BORROW: `litRef`: valid during the call
    /// BORROW: `lightRef`: light of the scene of the caller
    private divideByLitArea(
        parts: ArrayList<_WeilerAthertonShadedPart>,
        litRef: _WeilerAthertonLitFace,
        lightRef: Light,
        projection: Matrix4x4d,
    ): ArrayList<_WeilerAthertonShadedPart> {
        const result = new ArrayList<_WeilerAthertonShadedPart>();

        if (litRef.isWhole()) {
            for (const part of parts) {
                result.add(
                    new _WeilerAthertonShadedPart(
                        part.getArea(),
                        HiddenSurfaceRenderer.withLight(part.getLights(), lightRef),
                    ),
                );
            }
            return result;
        }

        const regions = new ArrayList<_WeilerAthertonArea>();
        /// BORROW: element of `litRef.getRegions()`; valid in this function
        for (const regionRef of litRef.getRegions()) {
            /// BORROW: result of `HiddenSurfaceRenderer.projectRegion`; valid in this function
            const areaRef: _WeilerAthertonArea | null = HiddenSurfaceRenderer.projectRegion(regionRef, projection);
            if (areaRef !== null) {
                regions.add(areaRef);
            }
        }
        for (const part of parts) {
            // Each lit region takes its part of what the previous ones left,
            // so regions that overlap (from the views of a cube) are counted
            // once
            let remaining = new ArrayList<_WeilerAthertonArea>();
            const litAreas = new ArrayList<_WeilerAthertonArea>();
            remaining.add(part.getArea());
            /// BORROW: element of `regions`; valid in this function
            for (const regionRef of regions) {
                const next = new ArrayList<_WeilerAthertonArea>();
                /// BORROW: element of `remaining`; valid in this function
                for (const areaRef of remaining) {
                    if (!areaRef.overlapsBox(regionRef)) {
                        next.add(areaRef);
                        continue;
                    }
                    this.verifiedClip(regionRef, areaRef, litAreas, next);
                }
                remaining = next;
            }
            if (!litAreas.isEmpty()) {
                const lights: ArrayList<Light> = HiddenSurfaceRenderer.withLight(part.getLights(), lightRef);
                /// BORROW: element of `litAreas`; valid in this function
                for (const areaRef of litAreas) {
                    result.add(new _WeilerAthertonShadedPart(areaRef, lights));
                }
            }
            /// BORROW: element of `remaining`; valid in this function
            for (const areaRef of remaining) {
                result.add(new _WeilerAthertonShadedPart(areaRef, part.getLights()));
            }
        }
        return result;
    }

    /// BORROW: `lightRef`: light of the scene of the caller
    private static withLight(lights: ArrayList<Light>, lightRef: Light): ArrayList<Light> {
        const result = new ArrayList<Light>(lights);
        result.add(lightRef);
        return result;
    }

    /**
    Projects a lit region (in world coordinates) to the viewing space of the
    observer, clipped against its near and far planes.
    @return the region, with its main contours counterclockwise and its holes
    clockwise, or null if nothing of it is left
    */
    /// ARENA (return): area made by the renderer, or null; released with it
    private static projectRegion(
        region: ArrayList<ArrayList<Vector3Dd>>,
        projection: Matrix4x4d,
    ): _WeilerAthertonArea | null {
        /// OWN: handed to the new `_WeilerAthertonArea`
        const polygon = new Polygon2D();
        polygon.getLoops().length = 0;

        for (const contour of region) {
            let clipLoop = new ArrayList<Vector4Dd>();
            for (const p of contour) {
                clipLoop.add(projection.multiply(new Vector4Dd(p)));
            }
            clipLoop = HiddenSurfaceRenderer.clipAgainstPlane(clipLoop, 1.0);
            clipLoop = HiddenSurfaceRenderer.clipAgainstPlane(clipLoop, -1.0);
            if (clipLoop.size() < 3) {
                continue;
            }
            const loop = new ArrayList<number[]>();
            for (const p of clipLoop) {
                const ndc: Vector4Dd = p.dividedByW();
                loop.add([HiddenSurfaceRenderer.SCALE * ndc.x(), HiddenSurfaceRenderer.SCALE * ndc.y()]);
            }
            if (Math.abs(HiddenSurfaceRenderer.signedArea(loop)) > HiddenSurfaceRenderer.AREA_EPSILON) {
                HiddenSurfaceRenderer.addLoop(polygon, loop);
            }
        }
        if (polygon.getLoops().length === 0) {
            return null;
        }
        // The light and the observer see the same side of the face, so the
        // orientation is kept; it is checked anyway
        if (HiddenSurfaceRenderer.enclosedArea(polygon) < 0.0) {
            for (const loop of polygon.getLoops()) {
                Collections.reverse(loop.getVertices());
            }
        }
        /// ARENA: area made by the renderer; released with it
        const areaRef = new _WeilerAthertonArea(polygon);
        return areaRef.getArea() > HiddenSurfaceRenderer.AREA_EPSILON ? areaRef : null;
    }

    /// BORROW: `polygonRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    private static toNormalizedDeviceCoordinates(polygonRef: Polygon2D): Polygon2D {
        /// OWN: returned to the caller
        const ndc = new Polygon2D();
        ndc.getLoops().length = 0;
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            ndc.nextLoop();
            for (const v of loopRef.getVertices()) {
                ndc.addVertex(v.getX() / HiddenSurfaceRenderer.SCALE, v.getY() / HiddenSurfaceRenderer.SCALE);
            }
        }
        return ndc;
    }

    //= Hidden surface algorithm ==========================================

    /**
    Solves the hidden surface problem in the area of a clip polygon, as in
    [WEIL1977].215-216 (steps b, c and d), outputting the visible polygons of
    that area.
    @param clipPolygonRef source polygon whose original copy is the clip
    template
    @param polygonList polygons to sort
    @return the outside list: the parts of the polygons outside of the clip
    polygon, still to be solved
    */
    /// ARENA: `clipPolygonRef`: source made by the renderer; released with it
    private subdivide(
        clipPolygonRef: _WeilerAthertonSourcePolygon,
        polygonList: ArrayList<_WeilerAthertonPiece>,
    ): ArrayList<_WeilerAthertonPiece> {
        let insideList = new ArrayList<_WeilerAthertonPiece>();
        const outsideList = new ArrayList<_WeilerAthertonPiece>();
        let i: number;

        // Step b): x-y polygon area sort to the area of the clip polygon
        for (i = 0; i < polygonList.size(); i++) {
            this.clipPiece(clipPolygonRef, polygonList.get(i), insideList, outsideList);
        }

        // Step c): removal of the polygons behind the clip polygon
        insideList = this.removePolygonsBehind(clipPolygonRef, insideList);

        // Step d): a polygon in front of the clip polygon reveals an error in
        // the initial depth sort: the region is subdivided recursively with
        // the offending polygon as clip polygon and the inside list as input
        // (figure 3). If it is on the stack, it is a cyclic overlap
        // (figure 4a), and all the material behind it was already removed.
        while (true) {
            /// BORROW: `pieceRef`; valid in this function
            let offendingRef: _WeilerAthertonPiece | null = null;
            for (i = 0; i < insideList.size(); i++) {
                /// BORROW: element of `insideList`; valid in this function
                const pieceRef: _WeilerAthertonPiece = insideList.get(i);
                if (pieceRef.getSource() !== clipPolygonRef && !this.clipStack.contains(pieceRef.getSource())) {
                    offendingRef = pieceRef;
                    break;
                }
            }
            if (offendingRef === null) {
                break;
            }
            this.clipStack.add(clipPolygonRef);
            insideList = this.subdivide(offendingRef.getSource(), insideList);
            this.clipStack.remove(this.clipStack.size() - 1);
        }

        // The inside list is displayed: first the parts of the clip polygon,
        // then the parts of the cyclic overlaps, which are in front of it
        for (i = 0; i < insideList.size(); i++) {
            if (insideList.get(i).getSource() === clipPolygonRef) {
                this.display(insideList.get(i));
            }
        }
        for (i = 0; i < insideList.size(); i++) {
            if (insideList.get(i).getSource() !== clipPolygonRef) {
                this.display(insideList.get(i));
            }
        }
        return outsideList;
    }

    /**
    Clips a polygon to the area of the original copy of the clip polygon,
    placing its parts on the inside and outside lists.
    */
    /// ARENA: `pieceRef`: piece made by the renderer; released with it
    /// BORROW: `clipPolygonRef`: valid during the call
    private clipPiece(
        clipPolygonRef: _WeilerAthertonSourcePolygon,
        pieceRef: _WeilerAthertonPiece,
        insideList: ArrayList<_WeilerAthertonPiece>,
        outsideList: ArrayList<_WeilerAthertonPiece>,
    ): void {
        // The parts of a polygon are inside its own original copy
        if (pieceRef.getSource() === clipPolygonRef) {
            insideList.add(pieceRef);
            return;
        }
        // Areas that do not overlap need no clip
        if (!pieceRef.getArea().overlapsBox(clipPolygonRef.getTemplate())) {
            outsideList.add(pieceRef);
            return;
        }

        const inside = new ArrayList<_WeilerAthertonArea>();
        const outside = new ArrayList<_WeilerAthertonArea>();
        this.verifiedClip(clipPolygonRef.getTemplate(), pieceRef.getArea(), inside, outside);
        /// BORROW: element of `inside`; valid in this function
        for (const areaRef of inside) {
            insideList.add(new _WeilerAthertonPiece(areaRef, pieceRef.getSource()));
        }
        /// BORROW: element of `outside`; valid in this function
        for (const areaRef of outside) {
            outsideList.add(new _WeilerAthertonPiece(areaRef, pieceRef.getSource()));
        }
    }

    /**
    Step c) of [WEIL1977].216: the polygons of the inside list located behind
    the clip polygon are hidden from view. A polygon partially in front of
    it (penetrating it) is divided, and only its front part is kept.
    @return the new inside list
    */
    /// BORROW: `clipPolygonRef`: valid during the call
    private removePolygonsBehind(
        clipPolygonRef: _WeilerAthertonSourcePolygon,
        insideList: ArrayList<_WeilerAthertonPiece>,
    ): ArrayList<_WeilerAthertonPiece> {
        const remaining = new ArrayList<_WeilerAthertonPiece>();
        let i: number;

        for (i = 0; i < insideList.size(); i++) {
            /// BORROW: element of `insideList`; valid in this function
            const pieceRef: _WeilerAthertonPiece = insideList.get(i);
            if (pieceRef.getSource() === clipPolygonRef) {
                remaining.add(pieceRef);
                continue;
            }
            switch (HiddenSurfaceRenderer.classifyDepth(clipPolygonRef, pieceRef)) {
                case HiddenSurfaceRenderer.IN_FRONT:
                    remaining.add(pieceRef);
                    break;
                case HiddenSurfaceRenderer.PENETRATING:
                    this.addFrontPart(clipPolygonRef, pieceRef, remaining);
                    break;
                case HiddenSurfaceRenderer.BEHIND:
                default:
                    break;
            }
        }
        return remaining;
    }

    /**
    The difference between the depth of a piece and the depth of the clip
    polygon is an affine function over the x-y plane (both are planes in the
    viewing space), so its extremes over the piece are at its vertices.
    @return BEHIND if no part of the piece is in front of the clip polygon
    (including the coplanar case), IN_FRONT if no part is behind it, or
    PENETRATING otherwise
    */
    /// BORROW: `clipPolygonRef`, `pieceRef`: valid during the call
    private static classifyDepth(clipPolygonRef: _WeilerAthertonSourcePolygon, pieceRef: _WeilerAthertonPiece): number {
        let front = false;
        let behind = false;

        /// BORROW: element of `pieceRef.getArea().getPolygon().getLoops()`; valid in this function
        for (const loopRef of pieceRef.getArea().getPolygon().getLoops()) {
            for (const v of loopRef.getVertices()) {
                const difference: number =
                    pieceRef.getSource().depthAt(v.getX(), v.getY()) - clipPolygonRef.depthAt(v.getX(), v.getY());
                if (difference < -HiddenSurfaceRenderer.DEPTH_EPSILON) {
                    front = true;
                } else if (difference > HiddenSurfaceRenderer.DEPTH_EPSILON) {
                    behind = true;
                }
            }
        }
        if (front && behind) {
            return HiddenSurfaceRenderer.PENETRATING;
        }
        return front ? HiddenSurfaceRenderer.IN_FRONT : HiddenSurfaceRenderer.BEHIND;
    }

    /**
    Divides a piece penetrating the clip polygon by the projection of the
    intersection of their planes, where their depths are equal, keeping
    only the part in front of the clip polygon. The half plane in front is
    taken as a convex polygon covering the piece, to which the piece is
    clipped.
    */
    /// BORROW: `clipPolygonRef`, `pieceRef`: valid during the call
    private addFrontPart(
        clipPolygonRef: _WeilerAthertonSourcePolygon,
        pieceRef: _WeilerAthertonPiece,
        remaining: ArrayList<_WeilerAthertonPiece>,
    ): void {
        // Points with da*x + db*y + dc < 0 are in front of the clip polygon
        const da: number = pieceRef.getSource().getDepthSlopeX() - clipPolygonRef.getDepthSlopeX();
        const db: number = pieceRef.getSource().getDepthSlopeY() - clipPolygonRef.getDepthSlopeY();
        const dc: number = pieceRef.getSource().getDepthOffset() - clipPolygonRef.getDepthOffset();
        /// BORROW: result of `_WeilerAthertonPiece.getArea`; valid in this function
        const areaRef: _WeilerAthertonArea = pieceRef.getArea();
        const margin: number =
            1.0 + 0.01 * (areaRef.getMaxX() - areaRef.getMinX() + (areaRef.getMaxY() - areaRef.getMinY()));
        const box: number[][] = [
            [areaRef.getMinX() - margin, areaRef.getMinY() - margin],
            [areaRef.getMaxX() + margin, areaRef.getMinY() - margin],
            [areaRef.getMaxX() + margin, areaRef.getMaxY() + margin],
            [areaRef.getMinX() - margin, areaRef.getMaxY() + margin],
        ];
        const halfPlane = new ArrayList<number[]>();
        let i: number;

        // Sutherland-Hodgman clip of the (convex) box by the line
        for (i = 0; i < box.length; i++) {
            /// BORROW: element of `box`; valid in this function
            const pRef: number[] = box[i]!;
            /// BORROW: element of `box`; valid in this function
            const qRef: number[] = box[(i + 1) % box.length]!;
            const fp: number = da * pRef[0]! + db * pRef[1]! + dc;
            const fq: number = da * qRef[0]! + db * qRef[1]! + dc;
            if (fp <= 0.0) {
                halfPlane.add(pRef);
            }
            if ((fp < 0.0 && fq > 0.0) || (fp > 0.0 && fq < 0.0)) {
                const t: number = fp / (fp - fq);
                halfPlane.add([pRef[0]! + t * (qRef[0]! - pRef[0]!), pRef[1]! + t * (qRef[1]! - pRef[1]!)]);
            }
        }
        if (halfPlane.size() < 3) {
            return;
        }

        /// OWN: handed to the new `_WeilerAthertonArea`
        const frontRegion = new Polygon2D();
        /// BORROW: element of `halfPlane`; valid in this function
        for (const pRef of halfPlane) {
            frontRegion.addVertex(pRef[0]!, pRef[1]!);
        }
        const front = new ArrayList<_WeilerAthertonArea>();
        const back = new ArrayList<_WeilerAthertonArea>();
        this.verifiedClip(new _WeilerAthertonArea(frontRegion), areaRef, front, back);
        /// BORROW: element of `front`; valid in this function
        for (const partRef of front) {
            remaining.add(new _WeilerAthertonPiece(partRef, pieceRef.getSource()));
        }
    }

    /// ARENA: `pieceRef`: piece made by the renderer; released with it
    private display(pieceRef: _WeilerAthertonPiece): void {
        this.output.add(pieceRef);
    }

    //= Verified clips ====================================================

    /**
    Clips a subject polygon to the area of a clip polygon with
    `WeilerAthertonPolygonClipper`, verifying the result (see the class
    documentation): if it is not consistent, the clip is repeated with the
    clip polygon slightly moved. If no attempt succeeds, the clip is solved
    by the half planes of the clip polygon (`clipByConvexPolygon`), or of
    the convex trapezoids of a concave one (`trapezoids`).
    @param clipRef clip polygon
    @param subjectRef polygon to clip
    @param inside receives the parts of the subject inside the clip polygon
    @param outside receives the parts of the subject outside of it
    */
    /// ARENA: `subjectRef`: area made by the renderer; released with it
    /// BORROW: `clipRef`: valid during the call
    private verifiedClip(
        clipRef: _WeilerAthertonArea,
        subjectRef: _WeilerAthertonArea,
        inside: ArrayList<_WeilerAthertonArea>,
        outside: ArrayList<_WeilerAthertonArea>,
    ): void {
        let attempt: number;

        for (attempt = 0; attempt <= HiddenSurfaceRenderer.MAXIMUM_RETRIES; attempt++) {
            const shift: number = attempt * HiddenSurfaceRenderer.RETRY_SHIFT;
            // Golden angle: the directions of the moves do not repeat
            const angle: number = attempt * 2.399963229728653;
            /// BORROW: moved copy made here, or polygon of the clip area when `attempt` is 0; valid in this function
            const clipPolygonRef: Polygon2D =
                attempt === 0
                    ? clipRef.getPolygon()
                    : HiddenSurfaceRenderer.translated(
                          clipRef.getPolygon(),
                          shift * Math.cos(angle),
                          shift * Math.sin(angle),
                      );
            const insidePolygon = new Polygon2D();
            const outsidePolygon = new Polygon2D();

            this.clipper.clipPolygons(clipPolygonRef, subjectRef.getPolygon(), insidePolygon, outsidePolygon);
            if (this.clipper.isLastClipAbandoned()) {
                continue;
            }
            /// OWN: released at the end of this function
            const insideClean: Polygon2D | null = HiddenSurfaceRenderer.withoutDegenerateContours(insidePolygon);
            /// OWN: released at the end of this function
            const outsideClean: Polygon2D | null = HiddenSurfaceRenderer.withoutDegenerateContours(outsidePolygon);
            if (
                HiddenSurfaceRenderer.isConsistentClip(
                    clipRef,
                    clipPolygonRef,
                    subjectRef,
                    insideClean,
                    outsideClean,
                    shift,
                )
            ) {
                HiddenSurfaceRenderer.addWithoutSlivers(inside, insideClean);
                HiddenSurfaceRenderer.addWithoutSlivers(outside, outsideClean);
                return;
            }
        }

        // The clipper could not solve the contacts: a convex clip polygon
        // (the usual case) is solved exactly by half planes instead, and a
        // concave one by the half planes of its trapezoids
        if (HiddenSurfaceRenderer.isConvex(clipRef.getPolygon())) {
            HiddenSurfaceRenderer.clipByConvexPolygon(clipRef.getPolygon(), subjectRef, inside, outside);
            return;
        }
        let remaining = new ArrayList<_WeilerAthertonArea>();
        remaining.add(subjectRef);
        /// BORROW: element of `HiddenSurfaceRenderer.trapezoids(clipRef.getPolygon())`; valid in this function
        for (const trapezoidRef of HiddenSurfaceRenderer.trapezoids(clipRef.getPolygon())) {
            const next = new ArrayList<_WeilerAthertonArea>();
            /// ARENA: area made by the renderer; released with it
            const trapezoidAreaRef = new _WeilerAthertonArea(trapezoidRef);
            /// BORROW: element of `remaining`; valid in this function
            for (const areaRef of remaining) {
                if (areaRef.overlapsBox(trapezoidAreaRef)) {
                    HiddenSurfaceRenderer.clipByConvexPolygon(trapezoidRef, areaRef, inside, next);
                } else {
                    next.add(areaRef);
                }
            }
            remaining = next;
        }
        outside.addAll(remaining);
    }

    /**
    Decomposes a polygon (with holes, filled by the even-odd rule) in convex
    trapezoids that do not overlap: between each pair of consecutive x
    coordinates of its vertices, the edges crossing that vertical slab,
    sorted from bottom to top, bound the polygon by pairs.
    @return the trapezoids, counterclockwise and without repeated vertices
    */
    /// BORROW: `polygonRef`: valid during the call
    private static trapezoids(polygonRef: Polygon2D): ArrayList<Polygon2D> {
        const result = new ArrayList<Polygon2D>();
        const edges = new ArrayList<number[]>();
        const xs = new ArrayList<number>();

        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            const n: number = loopRef.getVertices().length;
            for (let i = 0; i < n; i++) {
                const p: Vertex2D = loopRef.getVertices()[i]!;
                const q: Vertex2D = loopRef.getVertices()[(i + 1) % n]!;
                xs.add(p.getX());
                if (p.getX() !== q.getX()) {
                    edges.add(
                        p.getX() < q.getX()
                            ? [p.getX(), p.getY(), q.getX(), q.getY()]
                            : [q.getX(), q.getY(), p.getX(), p.getY()],
                    );
                }
            }
        }
        Collections.sort(xs);
        for (let i = 0; i + 1 < xs.size(); i++) {
            const x0: number = xs.get(i);
            const x1: number = xs.get(i + 1);
            if (x1 <= x0) {
                continue;
            }
            const xm: number = (x0 + x1) / 2.0;
            const crossing = new ArrayList<number[]>();
            for (const e of edges) {
                if (e[0]! <= x0 && e[2]! >= x1) {
                    const slope: number = (e[3]! - e[1]!) / (e[2]! - e[0]!);
                    crossing.add([
                        e[1]! + slope * (x0 - e[0]!),
                        e[1]! + slope * (x1 - e[0]!),
                        e[1]! + slope * (xm - e[0]!),
                    ]);
                }
            }
            Collections.sort(crossing, { compare: (a: number[], b: number[]): number => Double.compare(a[2]!, b[2]!) });
            for (let j = 0; j + 1 < crossing.size(); j += 2) {
                const low: number[] = crossing.get(j);
                const high: number[] = crossing.get(j + 1);
                const corners = new ArrayList<number[]>();
                HiddenSurfaceRenderer.addDistinct(corners, x0, low[0]!);
                HiddenSurfaceRenderer.addDistinct(corners, x1, low[1]!);
                HiddenSurfaceRenderer.addDistinct(corners, x1, high[1]!);
                HiddenSurfaceRenderer.addDistinct(corners, x0, high[0]!);
                if (
                    corners.size() >= 3 &&
                    Math.abs(HiddenSurfaceRenderer.signedArea(corners)) > HiddenSurfaceRenderer.AREA_EPSILON
                ) {
                    /// OWN: handed to list `result`
                    const trapezoid = new Polygon2D();
                    trapezoid.getLoops().length = 0;
                    HiddenSurfaceRenderer.addLoop(trapezoid, corners);
                    result.add(trapezoid);
                }
            }
        }
        return result;
    }

    private static addDistinct(points: ArrayList<number[]>, x: number, y: number): void {
        if (!points.isEmpty()) {
            const last: number[] = points.get(points.size() - 1);
            const first: number[] = points.get(0);
            if (
                JavaMath.hypot(last[0]! - x, last[1]! - y) <= HiddenSurfaceRenderer.MINIMUM_EDGE_LENGTH ||
                JavaMath.hypot(first[0]! - x, first[1]! - y) <= HiddenSurfaceRenderer.MINIMUM_EDGE_LENGTH
            ) {
                return;
            }
        }
        points.add([x, y]);
    }

    /**
    Clips a polygon to a convex one, by the half planes of its edges
    (Sutherland-Hodgman, [FOLE1992].3.14.1, for each contour): the inside part
    is the subject within all the half planes, and the outside part is the
    union of the disjoint parts outside of each edge and inside of the
    previous ones. The parts may have degenerate edges along the clip edges,
    harmless for their areas.
    @param clipRef a convex counterclockwise polygon (see `isConvex`)
    */
    /// BORROW: `clipRef`, `subjectRef`: valid during the call
    private static clipByConvexPolygon(
        clipRef: Polygon2D,
        subjectRef: _WeilerAthertonArea,
        inside: ArrayList<_WeilerAthertonArea>,
        outside: ArrayList<_WeilerAthertonArea>,
    ): void {
        const vertices: Vertex2D[] = clipRef.getLoops()[0]!.getVertices();
        /// BORROW: last piece cut here, or polygon of the subject area at first; null when nothing is left
        let remainingRef: Polygon2D | null = subjectRef.getPolygon();
        const n: number = vertices.length;

        for (let i = 0; i < n && remainingRef !== null; i++) {
            const p: Vertex2D = vertices[i]!;
            const q: Vertex2D = vertices[(i + 1) % n]!;
            // An edge of (almost) no length gives no direction: its half
            // plane would cut at random
            if (JavaMath.hypot(q.getX() - p.getX(), q.getY() - p.getY()) <= HiddenSurfaceRenderer.MINIMUM_EDGE_LENGTH) {
                continue;
            }
            // Inside is at the left of the edge: a*x + b*y + c >= 0
            const a: number = -(q.getY() - p.getY());
            const b: number = q.getX() - p.getX();
            const c: number = -(a * p.getX() + b * p.getY());
            /// OWN: released at the end of this function
            const out: Polygon2D | null = HiddenSurfaceRenderer.clipByHalfPlane(remainingRef, -a, -b, -c);
            if (out !== null) {
                HiddenSurfaceRenderer.addWithoutSlivers(outside, out);
            }
            remainingRef = HiddenSurfaceRenderer.clipByHalfPlane(remainingRef, a, b, c);
        }
        if (remainingRef !== null) {
            HiddenSurfaceRenderer.addWithoutSlivers(inside, remainingRef);
        }
    }

    /**
    @return the part of a polygon where a*x + b*y + c >= 0 (each contour
    clipped by Sutherland-Hodgman), or null if nothing is left
    */
    /// BORROW: `polygonRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    private static clipByHalfPlane(polygonRef: Polygon2D, a: number, b: number, c: number): Polygon2D | null {
        /// OWN: released at the end of this function
        const result = new Polygon2D();
        result.getLoops().length = 0;
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            const clipped = new ArrayList<number[]>();
            const n: number = loopRef.getVertices().length;
            for (let i = 0; i < n; i++) {
                const p: Vertex2D = loopRef.getVertices()[i]!;
                const q: Vertex2D = loopRef.getVertices()[(i + 1) % n]!;
                const fp: number = a * p.getX() + b * p.getY() + c;
                const fq: number = a * q.getX() + b * q.getY() + c;
                if (fp >= 0.0) {
                    clipped.add([p.getX(), p.getY()]);
                }
                if (fp >= 0.0 !== fq >= 0.0) {
                    const t: number = fp / (fp - fq);
                    clipped.add([p.getX() + t * (q.getX() - p.getX()), p.getY() + t * (q.getY() - p.getY())]);
                }
            }
            if (clipped.size() >= 3) {
                HiddenSurfaceRenderer.addLoop(result, clipped);
            }
        }
        return HiddenSurfaceRenderer.withoutDegenerateContours(result);
    }

    /**
    @return true if the polygon has one contour, counterclockwise and convex
    */
    /// BORROW: `polygonRef`: valid during the call
    private static isConvex(polygonRef: Polygon2D): boolean {
        if (polygonRef.getLoops().length !== 1) {
            return false;
        }
        const vertices: Vertex2D[] = polygonRef.getLoops()[0]!.getVertices();
        const n: number = vertices.length;
        if (n < 3 || HiddenSurfaceRenderer.signedArea(polygonRef.getLoops()[0]!) <= 0.0) {
            return false;
        }
        for (let i = 0; i < n; i++) {
            const p: Vertex2D = vertices[i]!;
            const q: Vertex2D = vertices[(i + 1) % n]!;
            const r: Vertex2D = vertices[(i + 2) % n]!;
            const cross: number =
                (q.getX() - p.getX()) * (r.getY() - q.getY()) - (q.getY() - p.getY()) * (r.getX() - q.getX());
            const scale: number =
                JavaMath.hypot(q.getX() - p.getX(), q.getY() - p.getY()) *
                JavaMath.hypot(r.getX() - q.getX(), r.getY() - q.getY());
            if (cross < -1.0e-9 * scale) {
                return false;
            }
        }
        return true;
    }

    /**
    @return true if the inside and outside parts of a clip add up to the
    subject and are within the expected bounds
    */
    /// BORROW: `clipRef`, `clipPolygonRef`, `subjectRef`, `insideRef`, `outsideRef`: valid during the call
    private static isConsistentClip(
        clipRef: _WeilerAthertonArea,
        clipPolygonRef: Polygon2D,
        subjectRef: _WeilerAthertonArea,
        insideRef: Polygon2D | null,
        outsideRef: Polygon2D | null,
        shift: number,
    ): boolean {
        const insideArea: number = insideRef !== null ? HiddenSurfaceRenderer.enclosedArea(insideRef) : 0.0;
        const outsideArea: number = outsideRef !== null ? HiddenSurfaceRenderer.enclosedArea(outsideRef) : 0.0;
        const length: number = shift + HiddenSurfaceRenderer.SLIVER_WIDTH;
        const tolerance: number =
            1.0e-7 * subjectRef.getArea() +
            HiddenSurfaceRenderer.AREA_EPSILON +
            4.0 *
                length *
                (subjectRef.getPerimeter() +
                    2.0 *
                        (subjectRef.getMaxX() - subjectRef.getMinX() + (subjectRef.getMaxY() - subjectRef.getMinY())));

        if (insideArea < -tolerance || outsideArea < -tolerance) {
            return false;
        }
        if (Math.abs(insideArea + outsideArea - subjectRef.getArea()) > tolerance) {
            return false;
        }
        if (insideArea > Math.min(subjectRef.getArea(), clipRef.getArea()) + tolerance) {
            return false;
        }
        if (insideRef !== null) {
            const box: number[] = HiddenSurfaceRenderer.boundingBox(insideRef);
            const slack: number = 2.0 * length;
            if (
                box[0]! < Math.max(subjectRef.getMinX(), clipRef.getMinX()) - slack ||
                box[1]! < Math.max(subjectRef.getMinY(), clipRef.getMinY()) - slack ||
                box[2]! > Math.min(subjectRef.getMaxX(), clipRef.getMaxX()) + slack ||
                box[3]! > Math.min(subjectRef.getMaxY(), clipRef.getMaxY()) + slack
            ) {
                return false;
            }
        }
        if (outsideRef !== null) {
            const box: number[] = HiddenSurfaceRenderer.boundingBox(outsideRef);
            const slack: number = 2.0 * length;
            if (
                box[0]! < subjectRef.getMinX() - slack ||
                box[1]! < subjectRef.getMinY() - slack ||
                box[2]! > subjectRef.getMaxX() + slack ||
                box[3]! > subjectRef.getMaxY() + slack
            ) {
                return false;
            }
        }
        // At sample points of the four polygons, far from all their
        // borders, a point is in the inside part if and only if it is in the
        // subject and in the clip polygon, and it is in the outside part if
        // and only if it is in the subject and not in the clip polygon. It
        // fails when the clipper misses contacts of the contours: i.e. a
        // piece inscribed in the clip polygon (all its vertices on its
        // border), or a contour of the subject identical to the clip polygon
        const slack: number = 2.0 * length;
        const samples: ArrayList<number[]> = HiddenSurfaceRenderer.samplePoints(clipPolygonRef);
        samples.addAll(HiddenSurfaceRenderer.samplePoints(subjectRef.getPolygon()));
        if (insideRef !== null) {
            samples.addAll(HiddenSurfaceRenderer.samplePoints(insideRef));
        }
        if (outsideRef !== null) {
            samples.addAll(HiddenSurfaceRenderer.samplePoints(outsideRef));
        }
        const clipBorder = new _WeilerAthertonEdgeGrid(clipPolygonRef, slack);
        const subjectBorder = new _WeilerAthertonEdgeGrid(subjectRef.getPolygon(), slack);
        /// OWN: released at the end of this function
        const insideBorder: _WeilerAthertonEdgeGrid | null =
            insideRef !== null ? new _WeilerAthertonEdgeGrid(insideRef, slack) : null;
        /// OWN: released at the end of this function
        const outsideBorder: _WeilerAthertonEdgeGrid | null =
            outsideRef !== null ? new _WeilerAthertonEdgeGrid(outsideRef, slack) : null;
        for (const point of samples) {
            const x: number = point[0]!;
            const y: number = point[1]!;
            if (clipBorder.isNearBorder(x, y) || subjectBorder.isNearBorder(x, y)) {
                continue;
            }
            const inSubject: boolean = HiddenSurfaceRenderer.contains(subjectRef.getPolygon(), x, y);
            const inClip: boolean = HiddenSurfaceRenderer.contains(clipPolygonRef, x, y);
            if (
                !HiddenSurfaceRenderer.isOnExpectedSide(insideRef, insideBorder, x, y, inSubject && inClip) ||
                !HiddenSurfaceRenderer.isOnExpectedSide(outsideRef, outsideBorder, x, y, inSubject && !inClip)
            ) {
                return false;
            }
        }
        return true;
    }

    /**
    @param partRef a part of the clip result (null if empty)
    @param borderRef index of the edges of the part
    @param expected true if the point must be in the part
    @return true if the point is in the part as expected, or it is too close
    to its border to tell
    */
    /// BORROW: `partRef`, `borderRef`: valid during the call
    private static isOnExpectedSide(
        partRef: Polygon2D | null,
        borderRef: _WeilerAthertonEdgeGrid | null,
        x: number,
        y: number,
        expected: boolean,
    ): boolean {
        if (partRef === null) {
            return !expected;
        }
        return HiddenSurfaceRenderer.contains(partRef, x, y) === expected || borderRef!.isNearBorder(x, y);
    }

    /**
    @return sample points of a polygon, as {x, y} pairs: its vertices, the
    middle points of its edges, and the centroids of the triangles at its
    vertices (inside the polygon at its ears)
    */
    /// BORROW: `polygonRef`: valid during the call
    private static samplePoints(polygonRef: Polygon2D): ArrayList<number[]> {
        const points = new ArrayList<number[]>();
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            const n: number = loopRef.getVertices().length;
            for (let i = 0; i < n; i++) {
                const p: Vertex2D = loopRef.getVertices()[(i + n - 1) % n]!;
                const q: Vertex2D = loopRef.getVertices()[i]!;
                const r: Vertex2D = loopRef.getVertices()[(i + 1) % n]!;
                points.add([q.getX(), q.getY()]);
                points.add([(q.getX() + r.getX()) / 2.0, (q.getY() + r.getY()) / 2.0]);
                points.add([(p.getX() + q.getX() + r.getX()) / 3.0, (p.getY() + q.getY() + r.getY()) / 3.0]);
            }
        }
        return points;
    }

    /**
    Adds the parts of a clip result to a list, discarding the contours that
    are degenerate strips (see `SLIVER_WIDTH`).
    */
    /// BORROW: `polygonRef`: valid during the call
    private static addWithoutSlivers(list: ArrayList<_WeilerAthertonArea>, polygonRef: Polygon2D | null): void {
        if (polygonRef === null) {
            return;
        }
        /// OWN: handed to the new `_WeilerAthertonArea`
        const clean = new Polygon2D();
        let empty = true;
        clean.getLoops().length = 0;
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            const area: number = Math.abs(HiddenSurfaceRenderer.signedArea(loopRef));
            const halfPerimeter: number = HiddenSurfaceRenderer.perimeter(loopRef) / 2.0;
            if (halfPerimeter <= 0.0 || area / halfPerimeter < HiddenSurfaceRenderer.SLIVER_WIDTH) {
                continue;
            }
            HiddenSurfaceRenderer.copyLoop(clean, loopRef);
            empty = false;
        }
        if (!empty) {
            const area = new _WeilerAthertonArea(clean);
            if (area.getArea() > HiddenSurfaceRenderer.AREA_EPSILON) {
                list.add(area);
            }
        }
    }

    //= Input polygons ====================================================

    /**
    Transforms the faces of the solids to the viewing space, removing the
    faces facing away from the observer and clipping them to the view.
    */
    private buildInputPolygons(
        solids: ArrayList<SimpleBody> | readonly SimpleBody[],
        camera: Camera,
    ): ArrayList<_WeilerAthertonSourcePolygon> {
        const sources = new ArrayList<_WeilerAthertonSourcePolygon>();
        const projection: Matrix4x4d = camera.calculateProjectionMatrix();
        const depthSign: number = HiddenSurfaceRenderer.depthSign(camera, projection);
        /// OWN: handed to the new `_WeilerAthertonArea`
        const windowPolygon = new Polygon2D();
        let i: number;

        windowPolygon.addVertex(-HiddenSurfaceRenderer.SCALE, -HiddenSurfaceRenderer.SCALE);
        windowPolygon.addVertex(HiddenSurfaceRenderer.SCALE, -HiddenSurfaceRenderer.SCALE);
        windowPolygon.addVertex(HiddenSurfaceRenderer.SCALE, HiddenSurfaceRenderer.SCALE);
        windowPolygon.addVertex(-HiddenSurfaceRenderer.SCALE, HiddenSurfaceRenderer.SCALE);
        /// ARENA: area made by the renderer; released with it
        const windowRef = new _WeilerAthertonArea(windowPolygon);

        /// BORROW: element of `solids`; valid in this function
        for (const bodyRef of solids) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const geometryRef: Geometry | null = bodyRef.getGeometry();
            if (!(geometryRef instanceof PolyhedralBoundedSolid)) {
                continue;
            }
            /// BORROW: `geometryRef`; valid in this function
            const brepRef: PolyhedralBoundedSolid = geometryRef;
            const transform: Matrix4x4d = bodyRef.getTransformationMatrix();
            for (i = 0; i < brepRef.getPolygonsList().size(); i++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const faceRef: _PolyhedralBoundedSolidFace = brepRef.getPolygonsList().get(i)!;
                /// BORROW: result of `HiddenSurfaceRenderer.buildInputPolygon`; valid in this function
                const sourceRef: _WeilerAthertonSourcePolygon | null = this.buildInputPolygon(
                    faceRef,
                    bodyRef,
                    transform,
                    camera,
                    projection,
                    depthSign,
                    windowRef,
                );
                if (sourceRef !== null) {
                    sources.add(sourceRef);
                }
            }
        }
        return sources;
    }

    /// ARENA: `faceRef`: face of the B-rep solid of its body; released with the solid
    /// BORROW: `bodyRef`: kept in attribute `bodyRef`
    /// BORROW: `windowRef`: valid during the call
    /// ARENA (return): source made by the renderer, or null; released with it
    private buildInputPolygon(
        faceRef: _PolyhedralBoundedSolidFace,
        bodyRef: SimpleBody,
        transform: Matrix4x4d,
        camera: Camera,
        projection: Matrix4x4d,
        depthSign: number,
        windowRef: _WeilerAthertonArea,
    ): _WeilerAthertonSourcePolygon | null {
        /// OWN: released at the end of this function
        const worldPlane: InfinitePlane | null = HiddenSurfaceRenderer.worldContainingPlane(
            faceRef,
            bodyRef,
            transform,
        );
        if (worldPlane === null || !HiddenSurfaceRenderer.isFrontFace(worldPlane, camera)) {
            return null;
        }

        // Projection of each loop, clipped in homogeneous coordinates against
        // the near and far planes
        const loops = new ArrayList<ArrayList<number[]>>();
        let complete = true;
        for (let i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(i) ?? null;
            let clipLoop = new ArrayList<Vector4Dd>();
            if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
            /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge | null = loopRef.getBoundaryStartHalfEdge()!;
            /// BORROW: `heRef`; valid in this function
            const heStartRef: _PolyhedralBoundedSolidHalfEdge | null = heRef;
            do {
                if (heRef === null || heRef.getStartingVertex() === null) {
                    break;
                }
                clipLoop.add(
                    projection.multiply(new Vector4Dd(transform.multiply(heRef.getStartingVertex().getPosition()))),
                );
                heRef = heRef.next();
            } while (heRef !== heStartRef);

            for (const p of clipLoop) {
                if (p.z() + p.w() < 0.0 || p.w() - p.z() < 0.0) {
                    complete = false;
                }
            }
            clipLoop = HiddenSurfaceRenderer.clipAgainstPlane(clipLoop, 1.0);
            clipLoop = HiddenSurfaceRenderer.clipAgainstPlane(clipLoop, -1.0);
            if (clipLoop.size() < 3) {
                complete = false;
                continue;
            }
            const projectedLoop = new ArrayList<number[]>();
            for (const p of clipLoop) {
                const ndc: Vector4Dd = p.dividedByW();
                projectedLoop.add([
                    HiddenSurfaceRenderer.SCALE * ndc.x(),
                    HiddenSurfaceRenderer.SCALE * ndc.y(),
                    depthSign * ndc.z(),
                ]);
            }
            if (Math.abs(HiddenSurfaceRenderer.signedArea(projectedLoop)) > HiddenSurfaceRenderer.AREA_EPSILON) {
                loops.add(projectedLoop);
            }
        }
        if (loops.isEmpty()) {
            return null;
        }

        // The polygon clipper follows main contours counterclockwise and
        // holes clockwise: the main contour is the one of largest area
        let outer = 0;
        for (let i = 1; i < loops.size(); i++) {
            if (
                Math.abs(HiddenSurfaceRenderer.signedArea(loops.get(i))) >
                Math.abs(HiddenSurfaceRenderer.signedArea(loops.get(outer)))
            ) {
                outer = i;
            }
        }
        for (let i = 0; i < loops.size(); i++) {
            const area: number = HiddenSurfaceRenderer.signedArea(loops.get(i));
            if ((i === outer && area < 0.0) || (i !== outer && area > 0.0)) {
                Collections.reverse(loops.get(i));
            }
        }

        /// ARENA: source made by the renderer; released with it
        const sourceRef = new _WeilerAthertonSourcePolygon();
        if (!HiddenSurfaceRenderer.fitDepthPlane(loops.get(outer), sourceRef)) {
            // Seen edge-on
            return null;
        }

        /// OWN: handed to the new `_WeilerAthertonArea`
        const projected = new Polygon2D();
        projected.getLoops().length = 0;
        HiddenSurfaceRenderer.addLoop(projected, loops.get(outer));
        for (let i = 0; i < loops.size(); i++) {
            if (i !== outer) {
                HiddenSurfaceRenderer.addLoop(projected, loops.get(i));
            }
        }

        // Clip to the window of the view
        /// ARENA: area made by the renderer; released with it
        let templateRef = new _WeilerAthertonArea(projected);
        if (!templateRef.overlapsBox(windowRef)) {
            return null;
        }
        if (
            templateRef.getMinX() < windowRef.getMinX() ||
            templateRef.getMaxX() > windowRef.getMaxX() ||
            templateRef.getMinY() < windowRef.getMinY() ||
            templateRef.getMaxY() > windowRef.getMaxY()
        ) {
            const inside = new ArrayList<_WeilerAthertonArea>();
            const outside = new ArrayList<_WeilerAthertonArea>();
            this.verifiedClip(windowRef, templateRef, inside, outside);
            if (inside.isEmpty()) {
                return null;
            }
            templateRef = HiddenSurfaceRenderer.merged(inside);
            complete = false;
        }

        sourceRef.setTemplate(templateRef);
        sourceRef.setNearestDepth(Double.MAX_VALUE);
        /// BORROW: element of `templateRef.getPolygon().getLoops()`; valid in this function
        for (const loopRef of templateRef.getPolygon().getLoops()) {
            for (const v of loopRef.getVertices()) {
                sourceRef.setNearestDepth(Math.min(sourceRef.getNearestDepth(), sourceRef.depthAt(v.getX(), v.getY())));
            }
        }
        sourceRef.setBody(bodyRef);
        sourceRef.setFace(faceRef);
        sourceRef.setWorldPlane(worldPlane);
        sourceRef.setComplete(complete);
        return sourceRef;
    }

    /**
    Sutherland-Hodgman clip of a loop in homogeneous coordinates against the
    near (side = 1: z >= -w) or far (side = -1: z <= w) plane.
    */
    private static clipAgainstPlane(loop: ArrayList<Vector4Dd>, side: number): ArrayList<Vector4Dd> {
        const result = new ArrayList<Vector4Dd>();
        const n: number = loop.size();
        let i: number;

        for (i = 0; i < n; i++) {
            const p: Vector4Dd = loop.get(i);
            const q: Vector4Dd = loop.get((i + 1) % n);
            const dp: number = side * p.z() + p.w();
            const dq: number = side * q.z() + q.w();
            if (dp >= 0.0) {
                result.add(p);
            }
            if (dp >= 0.0 !== dq >= 0.0) {
                const t: number = dp / (dp - dq);
                result.add(p.multiply(1.0 - t).add(q.multiply(t)));
            }
        }
        return result;
    }

    /**
    Fits the depth plane of a projected loop with Newell's method (robust for
    concave loops), as depth = a*x + b*y + c.
    @return false if the plane is parallel to the line of sight
    */
    /// BORROW: `sourceRef`: valid during the call
    private static fitDepthPlane(loop: ArrayList<number[]>, sourceRef: _WeilerAthertonSourcePolygon): boolean {
        let nx = 0.0;
        let ny = 0.0;
        let nz = 0.0;
        let cx = 0.0;
        let cy = 0.0;
        let cz = 0.0;
        const n: number = loop.size();
        let i: number;

        for (i = 0; i < n; i++) {
            const p: number[] = loop.get(i);
            const q: number[] = loop.get((i + 1) % n);
            nx += (p[1]! - q[1]!) * (p[2]! + q[2]!);
            ny += (p[2]! - q[2]!) * (p[0]! + q[0]!);
            nz += (p[0]! - q[0]!) * (p[1]! + q[1]!);
            cx += p[0]!;
            cy += p[1]!;
            cz += p[2]!;
        }
        const length: number = Math.sqrt(nx * nx + ny * ny + nz * nz);
        if (length <= VSDK.EPSILON * VSDK.EPSILON || Math.abs(nz) <= 1.0e-12 * length) {
            return false;
        }
        cx /= n;
        cy /= n;
        cz /= n;
        sourceRef.setDepthSlopeX(-nx / nz);
        sourceRef.setDepthSlopeY(-ny / nz);
        sourceRef.setDepthOffset(cz - sourceRef.getDepthSlopeX() * cx - sourceRef.getDepthSlopeY() * cy);
        return true;
    }

    /**
    @return 1 if the depth of the normalized device coordinates grows away
    from the observer, -1 otherwise, so the depths used by the algorithm
    are always smaller closer to the observer
    */
    private static depthSign(camera: Camera, projection: Matrix4x4d): number {
        const front: Vector3Dd = camera.getFront().normalized();
        const near: number = camera.getNearPlaneDistance();
        const far: number = camera.getFarPlaneDistance();
        const p0: Vector3Dd = camera.getPosition().add(front.multiply(near + 0.25 * (far - near)));
        const p1: Vector3Dd = camera.getPosition().add(front.multiply(near + 0.75 * (far - near)));
        const z0: number = projection.multiply(new Vector4Dd(p0)).dividedByW().z();
        const z1: number = projection.multiply(new Vector4Dd(p1)).dividedByW().z();
        return z1 >= z0 ? 1.0 : -1.0;
    }

    /**
    Backplane removal: a face of a closed solid is seen only from the side
    its outward normal points to.
    */
    private static isFrontFace(worldPlane: InfinitePlane, camera: Camera): boolean {
        const n: Vector3Dd = worldPlane.getNormal();
        if (camera.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL) {
            return n.dotProduct(camera.getFront()) < 0.0;
        }
        // Signed distance from the plane to the eye
        const distance: number =
            n.x() * camera.getPosition().x() +
            n.y() * camera.getPosition().y() +
            n.z() * camera.getPosition().z() +
            worldPlane.getD();
        return distance > 0.0;
    }

    /**
    @return the plane of a face in world coordinates, with its outward
    normal (from the maintained plane of the face, a Newell fit, not from
    three vertices that could be at a reflex corner), or null if undefined
    */
    /// BORROW: `faceRef`, `bodyRef`: valid during the call
    /// OWN (return): new plane, or null; the caller keeps it
    private static worldContainingPlane(
        faceRef: _PolyhedralBoundedSolidFace,
        bodyRef: SimpleBody,
        transform: Matrix4x4d,
    ): InfinitePlane | null {
        /// OWN: released at the end of this function
        const localPlane: InfinitePlane | null = faceRef.getContainingPlane();
        let pointOnFace: Vector3Dd | null = null;

        if (localPlane === null) {
            return null;
        }
        for (let i = 0; i < faceRef.getBoundariesList().size() && pointOnFace === null; i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(i) ?? null;
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const heRef: _PolyhedralBoundedSolidHalfEdge | null =
                loopRef !== null ? loopRef.getBoundaryStartHalfEdge() : null;
            if (heRef !== null && heRef.getStartingVertex() !== null) {
                pointOnFace = heRef.getStartingVertex().getPosition();
            }
        }
        if (pointOnFace === null) {
            return null;
        }
        const worldNormal: Vector3Dd = bodyRef.transformNormalToWorld(localPlane.getNormal());
        if (worldNormal.length() <= VSDK.EPSILON) {
            return null;
        }
        return new InfinitePlane(worldNormal.normalized(), transform.multiply(pointOnFace));
    }

    //= 2D polygon utilities ==============================================

    /// BORROW: `polygonRef`: valid during the call
    private static addLoop(polygonRef: Polygon2D, loop: ArrayList<number[]>): void {
        polygonRef.nextLoop();
        for (const p of loop) {
            polygonRef.addVertex(p[0]!, p[1]!);
        }
    }

    /// BORROW: `polygonRef`, `loopRef`: valid during the call
    private static copyLoop(polygonRef: Polygon2D, loopRef: _Polygon2DContour): void {
        polygonRef.nextLoop();
        for (const v of loopRef.getVertices()) {
            polygonRef.addVertex(v.getX(), v.getY());
        }
    }

    /// BORROW: `polygonRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    private static translated(polygonRef: Polygon2D, dx: number, dy: number): Polygon2D {
        /// OWN: returned to the caller
        const result = new Polygon2D();
        result.getLoops().length = 0;
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            result.nextLoop();
            for (const v of loopRef.getVertices()) {
                result.addVertex(v.getX() + dx, v.getY() + dy);
            }
        }
        return result;
    }

    /**
    @return one area with all the contours of several areas (that do not
    overlap)
    */
    /// ARENA (return): area made by the renderer; released with it
    private static merged(areas: ArrayList<_WeilerAthertonArea>): _WeilerAthertonArea {
        if (areas.size() === 1) {
            return areas.get(0);
        }
        /// OWN: handed to the new `_WeilerAthertonArea`
        const result = new Polygon2D();
        result.getLoops().length = 0;
        /// BORROW: element of `areas`; valid in this function
        for (const areaRef of areas) {
            /// BORROW: element of `areaRef.getPolygon().getLoops()`; valid in this function
            for (const loopRef of areaRef.getPolygon().getLoops()) {
                HiddenSurfaceRenderer.copyLoop(result, loopRef);
            }
        }
        return new _WeilerAthertonArea(result);
    }

    /**
    Java's two `signedArea` overloads: the private one over a list of
    {x, y, ...} points, and the package-private one over a contour.
    */
    /// BORROW: `loopRef`: valid during the call
    public static signedArea(loopRef: ArrayList<number[]> | _Polygon2DContour): number {
        let area = 0.0;
        if (loopRef instanceof _Polygon2DContour) {
            const n: number = loopRef.getVertices().length;
            for (let i = 0; i < n; i++) {
                const p: Vertex2D = loopRef.getVertices()[i]!;
                const q: Vertex2D = loopRef.getVertices()[(i + 1) % n]!;
                area += p.getX() * q.getY() - q.getX() * p.getY();
            }
            return area / 2.0;
        }
        const n: number = loopRef.size();
        for (let i = 0; i < n; i++) {
            const p: number[] = loopRef.get(i);
            const q: number[] = loopRef.get((i + 1) % n);
            area += p[0]! * q[1]! - q[0]! * p[1]!;
        }
        return area / 2.0;
    }

    /**
    Java's two `perimeter` overloads: over a contour, and over all the
    contours of a polygon.
    */
    /// BORROW: `loopOrPolygonRef`: valid during the call
    public static perimeter(loopOrPolygonRef: _Polygon2DContour | Polygon2D): number {
        let length = 0.0;
        if (loopOrPolygonRef instanceof Polygon2D) {
            /// BORROW: element of `loopOrPolygonRef.getLoops()`; valid in this function
            for (const loopRef of loopOrPolygonRef.getLoops()) {
                length += HiddenSurfaceRenderer.perimeter(loopRef);
            }
            return length;
        }
        /// BORROW: parameter `loopOrPolygonRef`; valid in this function
        const loopRef: _Polygon2DContour = loopOrPolygonRef;
        const n: number = loopRef.getVertices().length;
        for (let i = 0; i < n; i++) {
            const p: Vertex2D = loopRef.getVertices()[i]!;
            const q: Vertex2D = loopRef.getVertices()[(i + 1) % n]!;
            length += JavaMath.hypot(q.getX() - p.getX(), q.getY() - p.getY());
        }
        return length;
    }

    /**
    @return the area enclosed by the contours of a polygon: its main contours
    are counterclockwise (positive area) and its holes clockwise (negative
    area), as the clipper keeps them
    */
    /// BORROW: `polygonRef`: valid during the call
    public static enclosedArea(polygonRef: Polygon2D): number {
        let area = 0.0;
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            area += HiddenSurfaceRenderer.signedArea(loopRef);
        }
        return area;
    }

    /**
    @return a copy of a clip result without its degenerate contours (with
    less than three vertices or with no area), or null if no contour is left
    */
    /// BORROW: `polygonRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static withoutDegenerateContours(polygonRef: Polygon2D): Polygon2D | null {
        /// OWN: returned to the caller
        const clean = new Polygon2D();
        let empty = true;

        clean.getLoops().length = 0;
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            if (
                loopRef.getVertices().length < 3 ||
                Math.abs(HiddenSurfaceRenderer.signedArea(loopRef)) <= HiddenSurfaceRenderer.AREA_EPSILON
            ) {
                continue;
            }
            HiddenSurfaceRenderer.copyLoop(clean, loopRef);
            empty = false;
        }
        return empty ? null : clean;
    }

    /**
    @return true if the point is inside the polygon, for the even-odd rule
    */
    /// BORROW: `polygonRef`: valid during the call
    public static contains(polygonRef: Polygon2D, x: number, y: number): boolean {
        let inside = false;
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            if (loopRef.getVertices().length >= 3 && HiddenSurfaceRenderer.containsInLoop(loopRef, x, y)) {
                inside = !inside;
            }
        }
        return inside;
    }

    /// BORROW: `loopRef`: valid during the call
    private static containsInLoop(loopRef: _Polygon2DContour, x: number, y: number): boolean {
        let inside = false;
        const n: number = loopRef.getVertices().length;
        for (let i = 0, j = n - 1; i < n; j = i++) {
            const a: Vertex2D = loopRef.getVertices()[i]!;
            const b: Vertex2D = loopRef.getVertices()[j]!;
            if (
                a.getY() > y !== b.getY() > y &&
                x < ((b.getX() - a.getX()) * (y - a.getY())) / (b.getY() - a.getY()) + a.getX()
            ) {
                inside = !inside;
            }
        }
        return inside;
    }

    /**
    @return {minX, minY, maxX, maxY} of the vertices of a polygon
    */
    /// BORROW: `polygonRef`: valid during the call
    public static boundingBox(polygonRef: Polygon2D): number[] {
        const box: number[] = [Double.MAX_VALUE, Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE];
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const loopRef of polygonRef.getLoops()) {
            for (const v of loopRef.getVertices()) {
                box[0] = Math.min(box[0]!, v.getX());
                box[1] = Math.min(box[1]!, v.getY());
                box[2] = Math.max(box[2]!, v.getX());
                box[3] = Math.max(box[3]!, v.getY());
            }
        }
        return box;
    }
}

export namespace HiddenSurfaceRenderer {
    /**
    A visible area of a face of a solid, output of the algorithm.
    */
    export class VisiblePolygon extends RenderingElement {
        /// Visible area, on the x-y plane of the normalized device coordinates
        /// of the camera (from <-1, -1> at the lower left corner of the view
        /// to <1, 1> at its upper right corner). Main contours are
        /// counterclockwise and holes clockwise.
        /// OWN: part of this object; released with it
        private readonly area: Polygon2D;
        /// Body the face belongs to
        /// BORROW: body of the scene of the caller; must outlive this object
        private readonly bodyRef: SimpleBody;
        /// Face whose visible area is given
        /// ARENA: face of the B-rep solid of its body; released with the solid
        private readonly faceRef: _PolyhedralBoundedSolidFace;
        /// Plane of the face in world coordinates, with an outward normal
        private readonly worldPlane: InfinitePlane;
        /// Lights reaching the area (ambient lights included), or null if
        /// shadows were not computed
        /// OWN: part of this object; released with it
        private readonly lights: ArrayList<Light> | null;

        /** Package-private in Java. */
        /// OWN: `areaRef`: ownership passes to this object; released with it
        /// OWN: `lights`: list; ownership passes to this object; released with it; its lights belong to the scene
        /// BORROW: `sourceRef`: valid during the call
        public constructor(area: Polygon2D, sourceRef: _WeilerAthertonSourcePolygon, lights: ArrayList<Light> | null) {
            super();
            this.area = area;
            this.bodyRef = sourceRef.getBody()!;
            this.faceRef = sourceRef.getFace()!;
            this.worldPlane = sourceRef.getWorldPlane()!;
            this.lights = lights;
        }

        /// BORROW (return): attribute `areaRef`
        public getArea(): Polygon2D {
            return this.area;
        }

        /// BORROW (return): attribute `bodyRef`
        public getBody(): SimpleBody {
            return this.bodyRef;
        }

        /// ARENA (return): face of the B-rep solid of its body; released with the solid
        public getFace(): _PolyhedralBoundedSolidFace {
            return this.faceRef;
        }

        public getWorldPlane(): InfinitePlane {
            return this.worldPlane;
        }

        /// BORROW (return): attribute `lights`
        public getLights(): ArrayList<Light> | null {
            return this.lights;
        }
    }
}
