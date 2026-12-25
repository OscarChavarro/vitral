//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { ColorRgb } from "../common/color/ColorRgb.js";
import { VSDK } from "../common/VSDK.js";
import type { Vector3Dd } from "../common/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../environment/camera/Camera.js";
import { _PolyhedralBoundedSolidFaceValidator } from "../environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.js";
import type { InfinitePlane } from "../environment/geometry/surface/InfinitePlane.js";
import type { PolyhedralBoundedSolid } from "../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidFace } from "../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { RendererConfiguration } from "../environment/material/RendererConfiguration.js";
import { BoundingBoxPainter } from "./BoundingBoxPainter.js";
import { CurvedArrowOverPlaneBuilder } from "./CurvedArrowOverPlaneBuilder.js";
import type { Gizmo3DDrawList } from "./gizmo/Gizmo3DDrawList.js";
import { HiddenLineRenderer } from "./hiddenLine/HiddenLineRenderer.js";

/**
Port of `vsdk.toolkit.render.PolyhedralBoundedSolidDebugPainter`.

Line and point presentations of a `PolyhedralBoundedSolid` used to inspect
and debug it, shared by every adapter that draws them (they only walk the
`Gizmo3DDrawList` built here), in the space of the solid:

- `paintEdges`: its edges, in their debug color, `EDGE_LINE_WIDTH` pixels
  wide (`MARKED_EDGE_LINE_WIDTH` when the debug color is not white).
- `paintVertices`: its vertices, in their debug color, of
  `VERTEX_POINT_SIZE` pixels (`MARKED_VERTEX_POINT_SIZE` when the debug
  color is not red).
- `paintVertexNormals`: at each vertex of each face, a segment along the
  normal of the face, from `NORMAL_LINE_LENGTH / 100` to
  `NORMAL_LINE_LENGTH`, in `NORMAL_COLOR`.
- `paintDegenerateFaces`: the boundary of the faces that are not a valid
  planar surface (see `_PolyhedralBoundedSolidFaceValidator`), drawn
  instead of their surface, `DEGENERATE_FACE_LINE_WIDTH` pixels wide in
  `DEGENERATE_FACE_COLOR`.
- `paintFaceBoundaries`: the half edges of the loops of a face (or of all
  of them) as arrows curved over the plane of the face (see
  `CurvedArrowOverPlaneBuilder`), counterclockwise for the outer loop and
  clockwise for the holes, in the color of the face (`colorForFaceIndex`).
- `paintEdgeVisibility`: the edges classified as seen from a camera
  (hidden, contour or visible) and, for one edge, the normals of its faces
  and samples of its quantitative invisibility.
- `paint`: the overlays a `RendererConfiguration` asks for over the
  surfaces (edges, vertices, normals, bounding volume and selection
  corners) and the degenerate faces, always.

Wires are pushed towards the viewer by `WIREFRAME_DEPTH_BIAS`, the points by
`POINTS_DEPTH_BIAS`, and the other marks by `HIGHLIGHT_DEPTH_BIAS`.
*/
export class PolyhedralBoundedSolidDebugPainter {
    public static readonly WIREFRAME_DEPTH_BIAS = -1.0e-4;
    public static readonly POINTS_DEPTH_BIAS = -2.0e-4;
    public static readonly HIGHLIGHT_DEPTH_BIAS = -3.0e-4;
    public static readonly EDGE_LINE_WIDTH = 1.0;
    public static readonly MARKED_EDGE_LINE_WIDTH = 6.0;
    public static readonly VERTEX_POINT_SIZE = 5.0;
    public static readonly MARKED_VERTEX_POINT_SIZE = 15.0;
    public static readonly NORMAL_LINE_LENGTH = 0.2;
    public static readonly NORMAL_COLOR = new ColorRgb(1, 1, 0);
    public static readonly DEGENERATE_FACE_LINE_WIDTH = 5.0;
    public static readonly DEGENERATE_FACE_COLOR = new ColorRgb(1, 1, 0);
    public static readonly SELECTED_FACE_LINE_WIDTH = 2.0;
    public static readonly FACE_LINE_WIDTH = 1.0;
    public static readonly EDGE_ARROW_SIZE = 0.5;
    public static readonly EDGE_ARROW_CURVE_OFFSET = 0.1;
    public static readonly HIDDEN_EDGE_COLOR = new ColorRgb(0, 0, 0);
    public static readonly HIDDEN_EDGE_LINE_WIDTH = 1.0;
    public static readonly CONTOUR_EDGE_COLOR = new ColorRgb(1, 0, 0);
    public static readonly CONTOUR_EDGE_LINE_WIDTH = 4.0;
    public static readonly VISIBLE_EDGE_COLOR = new ColorRgb(0.8, 0, 0);
    public static readonly VISIBLE_EDGE_LINE_WIDTH = 2.0;
    /// Length of the normals of the two faces of an edge, at its middle
    public static readonly EDGE_FACE_NORMAL_LENGTH = 0.1;
    public static readonly EDGE_FACE1_NORMAL_COLOR = new ColorRgb(1, 1, 0);
    public static readonly EDGE_FACE2_NORMAL_COLOR = new ColorRgb(0, 1, 1);
    /// Samples of the quantitative invisibility along an edge
    public static readonly EDGE_SAMPLES = 20;
    public static readonly VISIBLE_SAMPLE_COLOR = new ColorRgb(0, 1, 0);
    public static readonly VISIBLE_SAMPLE_SIZE = 4.0;
    public static readonly HIDDEN_SAMPLE_COLOR = new ColorRgb(0, 0, 1);
    public static readonly HIDDEN_SAMPLE_SIZE = 2.0;

    private constructor() {}

    /**
    Adds the overlays asked for by a configuration, in this order: edges
    (wires), vertices (points), normals, bounding volume (in its configured
    color), selection corners, and the degenerate faces (always).
    @param out list receiving the primitives
    @param solid the solid
    @param quality the configuration
    */
    public static paint(
        out: Gizmo3DDrawList | null,
        solid: PolyhedralBoundedSolid | null,
        quality: RendererConfiguration | null,
    ): void {
        if (out === null || solid === null || quality === null) {
            return;
        }
        const P = PolyhedralBoundedSolidDebugPainter;
        if (quality.isWiresSet()) {
            P.paintEdges(out, solid);
        }
        if (quality.isPointsSet()) {
            P.paintVertices(out, solid);
        }
        if (quality.isNormalsSet()) {
            P.paintVertexNormals(out, solid);
        }
        if (quality.isBoundingVolumeSet()) {
            BoundingBoxPainter.paintEdges(
                out,
                solid.getMinMax(),
                quality.getBoundingVolumeColor(),
                P.HIGHLIGHT_DEPTH_BIAS,
            );
        }
        if (quality.isSelectionCornersSet()) {
            BoundingBoxPainter.paintSelectionCorners(out, solid.getMinMax(), P.HIGHLIGHT_DEPTH_BIAS);
        }
        P.paintDegenerateFaces(out, solid);
    }

    /**
    Adds the edges of the solid with both half edges, in their debug color.
    */
    public static paintEdges(out: Gizmo3DDrawList, solid: PolyhedralBoundedSolid): void {
        const P = PolyhedralBoundedSolidDebugPainter;
        for (let i = 0; i < solid.getEdgesList().size(); i++) {
            const edge = solid.getEdgesList().get(i)!;
            if (edge.getRightHalf() === null || edge.getLeftHalf() === null) {
                continue;
            }
            const start: Vector3Dd | null = edge.getRightHalf()!.getStartingVertex().getPosition();
            const end: Vector3Dd | null = edge.getLeftHalf()!.getStartingVertex().getPosition();
            if (start === null || end === null) {
                continue;
            }
            const c = edge.getDebugColor();
            const white = c.r() >= 1 - VSDK.EPSILON && c.g() >= 1 - VSDK.EPSILON && c.b() >= 1 - VSDK.EPSILON;
            out.addSegment(start, end, c, white ? P.EDGE_LINE_WIDTH : P.MARKED_EDGE_LINE_WIDTH, P.WIREFRAME_DEPTH_BIAS);
        }
    }

    /**
    Adds the vertices of the solid, in their debug color.
    */
    public static paintVertices(out: Gizmo3DDrawList, solid: PolyhedralBoundedSolid): void {
        const P = PolyhedralBoundedSolidDebugPainter;
        for (let i = 0; i < solid.getVerticesList().size(); i++) {
            const vertex = solid.getVerticesList().get(i)!;
            const c = vertex.getDebugColor();
            const red = c.r() >= 1 - VSDK.EPSILON && c.g() <= VSDK.EPSILON && c.b() <= VSDK.EPSILON;
            out.addPoint(
                vertex.getPosition(),
                c,
                red ? P.VERTEX_POINT_SIZE : P.MARKED_VERTEX_POINT_SIZE,
                P.POINTS_DEPTH_BIAS,
            );
        }
    }

    /**
    Adds, for each vertex of each face with a containing plane, the normal
    of the face.
    */
    public static paintVertexNormals(out: Gizmo3DDrawList, solid: PolyhedralBoundedSolid): void {
        const P = PolyhedralBoundedSolidDebugPainter;
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            const plane = face.getContainingPlane();
            if (plane === null) {
                continue;
            }
            const normal = plane.getNormal().normalized();

            for (let j = 0; j < face.getBoundariesList().size(); j++) {
                const loop = face.getBoundariesList().get(j);
                if (loop === null || loop.getBoundaryStartHalfEdge() === null) {
                    continue;
                }
                let he: _PolyhedralBoundedSolidHalfEdge | null = loop.getBoundaryStartHalfEdge()!;
                const start = he;
                do {
                    he = he.next();
                    if (he === null) {
                        break;
                    }
                    const p = he.getStartingVertex().getPosition();
                    out.addSegment(
                        p.add(normal.multiply(P.NORMAL_LINE_LENGTH / 100.0)),
                        p.add(normal.multiply(P.NORMAL_LINE_LENGTH)),
                        P.NORMAL_COLOR,
                        1.0,
                        P.HIGHLIGHT_DEPTH_BIAS,
                    );
                } while (he !== start);
            }
        }
    }

    /**
    @param face a face
    @return true if the face is drawn as its boundary instead of its surface
    (see `_PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate`)
    */
    public static isDrawnAsBoundaryOnly(face: _PolyhedralBoundedSolidFace): boolean {
        return _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face);
    }

    /**
    Adds the boundary of the faces drawn as boundary only (see
    `isDrawnAsBoundaryOnly`).
    */
    public static paintDegenerateFaces(out: Gizmo3DDrawList, solid: PolyhedralBoundedSolid): void {
        const P = PolyhedralBoundedSolidDebugPainter;
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            if (P.isDrawnAsBoundaryOnly(face)) {
                P.paintFaceBoundary(out, face);
            }
        }
    }

    /**
    Adds the segments of the loops of a face, as the boundary of a face
    drawn as boundary only.
    */
    public static paintFaceBoundary(out: Gizmo3DDrawList, face: _PolyhedralBoundedSolidFace | null): void {
        if (face === null) {
            return;
        }
        const P = PolyhedralBoundedSolidDebugPainter;
        for (let j = 0; j < face.getBoundariesList().size(); j++) {
            const loop = face.getBoundariesList().get(j);
            if (loop === null || loop.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            let he: _PolyhedralBoundedSolidHalfEdge = loop.getBoundaryStartHalfEdge()!;
            const start = he;
            do {
                const next = he.next();
                if (next === null) {
                    break;
                }
                out.addSegment(
                    he.getStartingVertex().getPosition(),
                    next.getStartingVertex().getPosition(),
                    P.DEGENERATE_FACE_COLOR,
                    P.DEGENERATE_FACE_LINE_WIDTH,
                    P.HIGHLIGHT_DEPTH_BIAS,
                );
                he = next;
            } while (he !== start);
        }
    }

    /**
    @param index index of a face in the solid
    @return the color of its boundary in `paintFaceBoundaries`, one of 8
    */
    public static colorForFaceIndex(index: number): ColorRgb {
        switch (index % 8) {
            case 0:
                return new ColorRgb(1, 0, 0);
            case 1:
                return new ColorRgb(0, 1, 0);
            case 2:
                return new ColorRgb(0, 0, 1);
            case 3:
                return new ColorRgb(0, 1, 1);
            case 4:
                return new ColorRgb(1, 0, 1);
            case 5:
                return new ColorRgb(0.5, 0, 0);
            case 6:
                return new ColorRgb(0, 0.5, 0);
            default:
                return new ColorRgb(0.6, 0.5, 0.4);
        }
    }

    /**
    Adds the half edges of the faces as curved arrows.
    @param out list receiving the segments
    @param solid the solid
    @param faceIndex index of the only face to add (`SELECTED_FACE_LINE_WIDTH`
    pixels wide), or -1 for all of them (`FACE_LINE_WIDTH` pixels wide);
    nothing is added for less than -1
    */
    public static paintFaceBoundaries(
        out: Gizmo3DDrawList,
        solid: PolyhedralBoundedSolid | null,
        faceIndex: number,
    ): void {
        if (solid === null || solid.getPolygonsList() === null || faceIndex < -1) {
            return;
        }
        const P = PolyhedralBoundedSolidDebugPainter;
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            if (faceIndex > -1 && i !== faceIndex) {
                continue;
            }
            const face = solid.getPolygonsList().get(i)!;
            const width = i === faceIndex ? P.SELECTED_FACE_LINE_WIDTH : P.FACE_LINE_WIDTH;
            const color = P.colorForFaceIndex(i);

            for (let j = 0; j < face.getBoundariesList().size(); j++) {
                const loop = face.getBoundariesList().get(j);
                if (loop === null || loop.getBoundaryStartHalfEdge() === null) {
                    continue;
                }
                let he: _PolyhedralBoundedSolidHalfEdge = loop.getBoundaryStartHalfEdge()!;
                const start = he;
                do {
                    const next = he.next();
                    if (next === null) {
                        break;
                    }
                    P.addHalfEdgeArrow(out, he, next, j === 0 ? 1.0 : -1.0, color, width);
                    he = next;
                } while (he !== start);
            }
        }
    }

    /**
    Adds the arrow from the start of a half edge to the start of the next
    one, curved over the plane of the half edge and the next two vertices
    (or of the face, when those are aligned); a straight segment when there
    is no such plane.
    */
    private static addHalfEdgeArrow(
        out: Gizmo3DDrawList,
        he: _PolyhedralBoundedSolidHalfEdge,
        next: _PolyhedralBoundedSolidHalfEdge,
        invert: number,
        color: ColorRgb,
        width: number,
    ): void {
        const P = PolyhedralBoundedSolidDebugPainter;
        if (he.getStartingVertex() === null || next.getStartingVertex() === null) {
            return;
        }
        const startPoint = he.getStartingVertex().getPosition();
        const endPoint = next.getStartingVertex().getPosition();
        const nextNext = next.next();

        if (nextNext === null || nextNext.getStartingVertex() === null) {
            out.addSegment(startPoint, endPoint, color, width, P.HIGHLIGHT_DEPTH_BIAS);
            return;
        }
        const thirdPoint = nextNext.getStartingVertex().getPosition();
        const a = endPoint.subtract(startPoint);
        const b = thirdPoint.subtract(startPoint);
        if (a.length() <= VSDK.EPSILON || b.length() <= VSDK.EPSILON) {
            out.addSegment(startPoint, endPoint, color, width, P.HIGHLIGHT_DEPTH_BIAS);
            return;
        }

        let planeNormal = a.normalized().crossProduct(b.normalized());
        if (planeNormal.length() <= VSDK.EPSILON) {
            const containingPlane: InfinitePlane | null =
                he.getParentLoop() !== null && he.getParentLoop().getParentFace() !== null
                    ? he.getParentLoop().getParentFace().getContainingPlane()
                    : null;
            if (containingPlane === null || containingPlane.getNormal().length() <= VSDK.EPSILON) {
                out.addSegment(startPoint, endPoint, color, width, P.HIGHLIGHT_DEPTH_BIAS);
                return;
            }
            planeNormal = containingPlane.getNormal();
        }

        const segments = CurvedArrowOverPlaneBuilder.buildSegments(
            startPoint,
            endPoint,
            planeNormal.normalized(),
            invert,
            P.EDGE_ARROW_SIZE,
            P.EDGE_ARROW_CURVE_OFFSET,
        );

        for (let i = 0; i + 1 < segments.length; i += 2) {
            out.addSegment(segments[i]!, segments[i + 1]!, color, width, P.HIGHLIGHT_DEPTH_BIAS);
        }
    }

    /**
    Adds the edges classified as seen from a camera: hidden (both faces
    away from the camera) in `HIDDEN_EDGE_COLOR`, contour (one face away) in
    `CONTOUR_EDGE_COLOR` and visible in `VISIBLE_EDGE_COLOR` (also when
    there is no camera). For one edge seen from a camera, also the normals of
    its two faces at its middle and, if it is not hidden, `EDGE_SAMPLES`
    samples along it, `VISIBLE_SAMPLE_COLOR` where its quantitative
    invisibility is 0 and `HIDDEN_SAMPLE_COLOR` elsewhere.
    @param out list receiving the primitives
    @param solid the solid
    @param camera the camera, or null
    @param edgeIndex index of the only edge to add, or -1 for all of them;
    nothing is added for less than -1
    */
    public static paintEdgeVisibility(
        out: Gizmo3DDrawList,
        solid: PolyhedralBoundedSolid,
        camera: Camera | null,
        edgeIndex: number,
    ): void {
        const P = PolyhedralBoundedSolidDebugPainter;
        for (let i = 0; edgeIndex >= -1 && i < solid.getEdgesList().size(); i++) {
            if (i !== edgeIndex && edgeIndex > -1) {
                continue;
            }

            const edge = solid.getEdgesList().get(i)!;
            if (edge.getLeftHalf() === null || edge.getRightHalf() === null) {
                continue;
            }
            const start: Vector3Dd | null = edge.getRightHalf()!.getStartingVertex().getPosition();
            const end: Vector3Dd | null = edge.getLeftHalf()!.getStartingVertex().getPosition();
            if (start === null || end === null) {
                continue;
            }
            const face1 = edge.getLeftHalf()!.getParentLoop().getParentFace();
            const face2 = edge.getRightHalf()!.getParentLoop().getParentFace();

            let color = P.VISIBLE_EDGE_COLOR;
            let width = P.VISIBLE_EDGE_LINE_WIDTH;
            let visible = true;
            if (camera !== null) {
                const f1 = HiddenLineRenderer.isFaceVisibleFromCamera(face1, camera) >= 0;
                const f2 = HiddenLineRenderer.isFaceVisibleFromCamera(face2, camera) >= 0;
                if (!f1 && !f2) {
                    color = P.HIDDEN_EDGE_COLOR;
                    width = P.HIDDEN_EDGE_LINE_WIDTH;
                    visible = false;
                } else if (f1 !== f2) {
                    color = P.CONTOUR_EDGE_COLOR;
                    width = P.CONTOUR_EDGE_LINE_WIDTH;
                }
            }
            out.addSegment(start, end, color, width, P.HIGHLIGHT_DEPTH_BIAS);

            if (edgeIndex > -1 && camera !== null) {
                const middle = start.add(end).multiply(0.5);
                const n1 = face1.getContainingPlane()!.getNormal();
                const n2 = face2.getContainingPlane()!.getNormal();
                out.addSegment(
                    middle,
                    middle.add(n1.multiply(P.EDGE_FACE_NORMAL_LENGTH)),
                    P.EDGE_FACE1_NORMAL_COLOR,
                    1.0,
                    P.HIGHLIGHT_DEPTH_BIAS,
                );
                out.addSegment(
                    middle,
                    middle.add(n2.multiply(P.EDGE_FACE_NORMAL_LENGTH)),
                    P.EDGE_FACE2_NORMAL_COLOR,
                    1.0,
                    P.HIGHLIGHT_DEPTH_BIAS,
                );

                let d = end.subtract(start);
                const length = d.length();
                if (visible && length > VSDK.EPSILON) {
                    d = d.normalized();
                    for (let t = VSDK.EPSILON; t < length; t += length / P.EDGE_SAMPLES) {
                        const p = start.add(d.multiply(t));
                        const qi = solid.computeQuantitativeInvisibility(camera.getPosition(), p);
                        if (qi === 0) {
                            out.addPoint(p, P.VISIBLE_SAMPLE_COLOR, P.VISIBLE_SAMPLE_SIZE, P.HIGHLIGHT_DEPTH_BIAS);
                        } else {
                            out.addPoint(p, P.HIDDEN_SAMPLE_COLOR, P.HIDDEN_SAMPLE_SIZE, P.HIGHLIGHT_DEPTH_BIAS);
                        }
                    }
                }
            }
        }
    }
}
