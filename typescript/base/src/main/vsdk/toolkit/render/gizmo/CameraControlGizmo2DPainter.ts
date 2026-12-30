//= References:                                                             =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisibility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,          =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { ColorRgb } from "../../common/color/ColorRgb.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Vector4Dd } from "../../mathCore/linealAlgebra/Vector4Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import type { Tube } from "../../environment/geometry/volume/Tube.js";
import type { PolyhedralBoundedSolid } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidFace } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { SimpleBody } from "../../environment/scene/SimpleBody.js";
import { CameraControlGizmo } from "../../gui/gizmo/CameraControlGizmo.js";
import type { ViewportElementScaler } from "../../gui/viewport/ViewportElementScaler.js";
import { Calligraphic2DBuffer } from "../../media/calligraphic/Calligraphic2DBuffer.js";
import { HiddenLineRenderer } from "../hiddenLine/HiddenLineRenderer.js";
import { Gizmo2DDrawList } from "./Gizmo2DDrawList.js";

/**
Presents a `CameraControlGizmo` (a ViewCube) as 2D primitives of a
`Gizmo2DDrawList`, for drawing surfaces without a 3D API, in the HUD area of
the gizmo:
  - The edges of its 27 parts (26 boxes and the compass tube), as boundary
    representations, with the hidden lines removed by the algorithm of Appel
    [APPE1967] (`HiddenLineRenderer.executeAppelAlgorithm`), seen from the
    HUD camera of the gizmo. Only the visible lines are presented (contours
    thicker), as overlay lines, so they are exact.
  - Under them, the faces of the parts that face the viewer, filled with the
    color of each part (the highlight of the region under the cursor, and
    the translucency of an inactive gizmo), sorted with the painter's
    algorithm [FOLE1992].15.5.
  - Over everything, the labels of the faces of the cube that face the
    viewer.

The boundary representations are exported once, and the lines are kept
while the orientation and size of the gizmo do not change, as the hidden
line removal is the expensive part.

Use one painter (and one draw list) for each gizmo, and draw that list after
the one of the other gizmos, as the HUD is over everything.
*/
export class CameraControlGizmo2DPainter {
    private static readonly COMPASS_SLICES: number = CameraControlGizmo.COMPASS_SLICES;
    private static readonly BASE_LABEL_FONT_SIZE: number = 9;
    private static readonly MIN_LABEL_VISIBILITY: number = 0.3;

    /// BORROW: gizmo of the last `paint`, kept only to compare it
    private cachedGizmoRef: CameraControlGizmo | null;
    /// Bodies with the boundary representations of the parts of the gizmo
    /// OWN: elements are part of this object; released with it
    private readonly brepParts: ArrayList<SimpleBody>;
    private cachedRotation: Matrix4x4d | null;
    private cachedSize: number;
    /// OWN: part of this object until `CameraControlGizmo2DPainter.updateHiddenLines`
    private contourLines: Calligraphic2DBuffer;
    /// OWN: part of this object until `CameraControlGizmo2DPainter.updateHiddenLines`
    private visibleLines: Calligraphic2DBuffer;

    public constructor() {
        this.cachedGizmoRef = null;
        this.brepParts = new ArrayList<SimpleBody>();
        this.cachedRotation = null;
        this.cachedSize = -1;
        this.contourLines = new Calligraphic2DBuffer();
        this.visibleLines = new Calligraphic2DBuffer();
    }

    /**
    Adds the primitives that present the gizmo, in pixels of its viewport.
    @param listRef list receiving the primitives
    @param gizmoRef gizmo to present, already placed (see
    `CameraControlGizmo.placeInViewport`) and with its HUD camera updated
    @param scalerRef scaler of the viewport set (sizes of lines and labels), or
    null for base sizes
    */
    /// BORROW: `listRef`, `scalerRef`: valid during the call
    /// BORROW: `gizmoRef`: kept in attribute `cachedGizmoRef`
    public paint(
        listRef: Gizmo2DDrawList,
        gizmoRef: CameraControlGizmo,
        scalerRef: ViewportElementScaler | null,
    ): void {
        if (!gizmoRef.isVisible()) {
            return;
        }
        this.prepareBreps(gizmoRef);
        this.updateHiddenLines(gizmoRef);

        /// BORROW: result of `CameraControlGizmo.getHudCamera`; valid in this function
        const hudRef: Camera = gizmoRef.getHudCamera();
        const projection: Matrix4x4d = hudRef.calculateProjectionMatrix();
        const viewDirection: Vector3Dd = hudRef.getFront();
        const opacity = gizmoRef.getOpacity();

        //- Faces, depth sorted ------------------------------------------
        for (let r = 0; r < CameraControlGizmo.NUMBER_OF_PARTS; r++) {
            const color = gizmoRef.getPartColor(r);
            if (r === CameraControlGizmo.COMPASS_REGION) {
                CameraControlGizmo2DPainter.addCompassFaces(
                    listRef,
                    gizmoRef,
                    projection,
                    viewDirection,
                    color,
                    opacity,
                );
            } else {
                CameraControlGizmo2DPainter.addBrepFaces(
                    listRef,
                    gizmoRef,
                    this.brepParts.get(r),
                    projection,
                    viewDirection,
                    color,
                    opacity,
                );
            }
        }

        //- Visible lines from the hidden line removal --------------------
        const lineWidth = scalerRef !== null ? scalerRef.scaleLength(1.0) : 1.0;
        const lineColor = gizmoRef.getLineColor();
        CameraControlGizmo2DPainter.addLines(listRef, gizmoRef, this.visibleLines, lineColor, lineWidth);
        CameraControlGizmo2DPainter.addLines(listRef, gizmoRef, this.contourLines, lineColor, 1.5 * lineWidth);

        CameraControlGizmo2DPainter.paintLabels(listRef, gizmoRef, scalerRef);
    }

    /**
    Adds only the labels of the faces that are seen enough (see
    `CameraControlGizmo.faceVisibility`), centered at their faces, for the
    presentations that draw the gizmo in 3D.
    @param listRef list receiving the labels
    @param gizmoRef gizmo to present, already placed (see
    `CameraControlGizmo.placeInViewport`) and with its HUD camera updated
    @param scalerRef scaler of the viewport set (size of the labels), or null
    for the base size
    */
    /// BORROW: `listRef`, `gizmoRef`, `scalerRef`: valid during the call
    public static paintLabels(
        listRef: Gizmo2DDrawList | null,
        gizmoRef: CameraControlGizmo | null,
        scalerRef: ViewportElementScaler | null,
    ): void {
        if (listRef === null || gizmoRef === null || !gizmoRef.isVisible()) {
            return;
        }
        const fontSize =
            scalerRef !== null
                ? scalerRef.scaleSize(CameraControlGizmo2DPainter.BASE_LABEL_FONT_SIZE)
                : CameraControlGizmo2DPainter.BASE_LABEL_FONT_SIZE;
        for (const face of gizmoRef.getFaceRegions()) {
            if (gizmoRef.faceVisibility(face) < CameraControlGizmo2DPainter.MIN_LABEL_VISIBILITY) {
                continue;
            }
            const p = gizmoRef.projectToViewport(gizmoRef.getFaceLabelPosition(face));
            listRef.addOverlayLabel(
                p[0]!,
                p[1]!,
                gizmoRef.getFaceLabel(face)!,
                gizmoRef.getLabelColor(),
                fontSize,
                Gizmo2DDrawList.Alignment.CENTER,
            );
        }
    }

    //= Caches ============================================================

    /// BORROW: `gizmoRef`: kept in attribute `cachedGizmoRef`
    private prepareBreps(gizmoRef: CameraControlGizmo): void {
        if (this.cachedGizmoRef === gizmoRef) {
            return;
        }
        this.cachedGizmoRef = gizmoRef;
        this.cachedRotation = null;
        this.brepParts.clear();
        for (let p = 0; p < CameraControlGizmo.NUMBER_OF_PARTS; p++) {
            /// BORROW: element of `gizmoRef.getParts()`; valid in this function
            const partRef = gizmoRef.getParts().get(p);
            /// OWN: new solid; ownership passes to the new body
            const brep = gizmoRef.exportPartToPolyhedralBoundedSolid(p);
            /// OWN: handed to list `brepParts`
            const body = new SimpleBody();
            body.setGeometry(brep);
            body.setPosition(partRef.getPosition());
            body.setRotation(new Matrix4x4d());
            body.setRotationInverse(new Matrix4x4d());
            body.setScale(new Vector3Dd(1, 1, 1));
            body.setMaterial(partRef.getMaterial());
            this.brepParts.add(body);
        }
    }

    /**
    [APPE1967] over the parts, only when the orientation or size changed.
    */
    /// BORROW: `gizmoRef`: valid during the call
    private updateHiddenLines(gizmoRef: CameraControlGizmo): void {
        /// BORROW: result of `CameraControlGizmo.getHudCamera`; valid in this function
        const hudRef = gizmoRef.getHudCamera();
        const rotation = hudRef.getRotation();

        if (
            this.cachedRotation !== null &&
            this.cachedSize === gizmoRef.getSizeInPixels() &&
            this.cachedRotation.epsilonEquals(rotation, 1e-9)
        ) {
            return;
        }
        this.cachedRotation = rotation;
        this.cachedSize = gizmoRef.getSizeInPixels();
        this.contourLines = new Calligraphic2DBuffer();
        this.visibleLines = new Calligraphic2DBuffer();
        const hiddenLines = new Calligraphic2DBuffer();

        HiddenLineRenderer.executeAppelAlgorithm(
            this.brepParts,
            hudRef,
            this.contourLines,
            this.visibleLines,
            hiddenLines,
        );
    }

    //= Primitives ========================================================

    /// BORROW: `listRef`, `gizmoRef`, `linesRef`: valid during the call
    private static addLines(
        listRef: Gizmo2DDrawList,
        gizmoRef: CameraControlGizmo,
        linesRef: Calligraphic2DBuffer,
        color: ColorRgb,
        width: number,
    ): void {
        const size = gizmoRef.getSizeInPixels();

        for (let i = 0; i < linesRef.getNumLines(); i++) {
            const line = linesRef.get2DLine(i);
            listRef.addOverlayLine(
                gizmoRef.getHudX() + ((line[0].x() + 1.0) / 2.0) * size,
                gizmoRef.getHudY() + ((1.0 - line[0].y()) / 2.0) * size,
                gizmoRef.getHudX() + ((line[1].x() + 1.0) / 2.0) * size,
                gizmoRef.getHudY() + ((1.0 - line[1].y()) / 2.0) * size,
                color,
                width,
            );
        }
    }

    /**
    A little of shading, so the sides of the cube seen at once differ: the
    color is dimmed by how much the face turns away from the viewer.
    */
    private static lambert(normal: Vector3Dd, viewDirection: Vector3Dd): number {
        const c = -normal.normalized().dotProduct(viewDirection.normalized());
        return 0.65 + 0.35 * JavaMath.max(0.0, c);
    }

    /**
    Adds the polygon of a face if it faces the viewer.
    */
    /// BORROW: `listRef`, `gizmoRef`: valid during the call
    private static addPolygon(
        listRef: Gizmo2DDrawList,
        gizmoRef: CameraControlGizmo,
        projection: Matrix4x4d,
        viewDirection: Vector3Dd,
        vertices: Vector3Dd[],
        normal: Vector3Dd,
        color: ColorRgb,
        opacity: number,
    ): void {
        if (normal.dotProduct(viewDirection) >= 0.0) {
            return;
        }
        const n = vertices.length;
        const x: number[] = new Array<number>(n).fill(0);
        const y: number[] = new Array<number>(n).fill(0);
        let depth = 0;
        const size = gizmoRef.getSizeInPixels();

        for (let i = 0; i < n; i++) {
            const ndc = projection.multiply(new Vector4Dd(vertices[i]!)).dividedByW();
            x[i] = gizmoRef.getHudX() + ((ndc.x() + 1.0) / 2.0) * size;
            y[i] = gizmoRef.getHudY() + ((1.0 - ndc.y()) / 2.0) * size;
            depth += ndc.z();
        }
        listRef.addPolygon(
            x,
            y,
            depth / n,
            color.multiply(CameraControlGizmo2DPainter.lambert(normal, viewDirection)),
            opacity,
        );
    }

    /// BORROW: `listRef`, `gizmoRef`, `bodyRef`: valid during the call
    private static addBrepFaces(
        listRef: Gizmo2DDrawList,
        gizmoRef: CameraControlGizmo,
        bodyRef: SimpleBody,
        projection: Matrix4x4d,
        viewDirection: Vector3Dd,
        color: ColorRgb,
        opacity: number,
    ): void {
        /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
        const solidRef = bodyRef.getGeometry() as PolyhedralBoundedSolid;
        const offset = bodyRef.getPosition();

        for (let i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef: _PolyhedralBoundedSolidFace = solidRef.getPolygonsList().get(i)!;
            if (faceRef.getBoundariesList().size() !== 1) {
                continue;
            }
            const points = new ArrayList<Vector3Dd>();
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const startRef: _PolyhedralBoundedSolidHalfEdge = faceRef
                .getBoundariesList()
                .get(0)!
                .getBoundaryStartHalfEdge()!;
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge = startRef;
            do {
                points.add(heRef.getStartingVertex().getPosition().add(offset));
                heRef = heRef.next()!;
            } while (heRef !== startRef);
            CameraControlGizmo2DPainter.addPolygon(
                listRef,
                gizmoRef,
                projection,
                viewDirection,
                points.toArray(),
                faceRef.getContainingPlane()!.getNormal(),
                color,
                opacity,
            );
        }
    }

    /**
    The compass is filled with quads computed from its parameters, as its
    caps (annuli) are not simple polygons.
    */
    /// BORROW: `listRef`, `gizmoRef`: valid during the call
    private static addCompassFaces(
        listRef: Gizmo2DDrawList,
        gizmoRef: CameraControlGizmo,
        projection: Matrix4x4d,
        viewDirection: Vector3Dd,
        color: ColorRgb,
        opacity: number,
    ): void {
        /// BORROW: element of `gizmoRef.getParts()`; valid in this function
        const partRef = gizmoRef.getParts().get(CameraControlGizmo.COMPASS_REGION);
        /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
        const tubeRef = partRef.getGeometry() as Tube;
        const ri = tubeRef.getInternalRadius();
        const re = tubeRef.getExternalRadius();
        const z0 = partRef.getPosition().z();
        const z1 = z0 + tubeRef.getHeight();
        const slices = CameraControlGizmo2DPainter.COMPASS_SLICES;

        for (let i = 0; i < slices; i++) {
            const a0 = (2 * JavaMath.PI * i) / slices;
            const a1 = (2 * JavaMath.PI * (i + 1)) / slices;
            const c0 = JavaMath.cos(a0),
                s0 = JavaMath.sin(a0);
            const c1 = JavaMath.cos(a1),
                s1 = JavaMath.sin(a1);
            const cm = JavaMath.cos((a0 + a1) / 2),
                sm = JavaMath.sin((a0 + a1) / 2);

            // Caps
            CameraControlGizmo2DPainter.addPolygon(
                listRef,
                gizmoRef,
                projection,
                viewDirection,
                [
                    new Vector3Dd(ri * c0, ri * s0, z1),
                    new Vector3Dd(re * c0, re * s0, z1),
                    new Vector3Dd(re * c1, re * s1, z1),
                    new Vector3Dd(ri * c1, ri * s1, z1),
                ],
                new Vector3Dd(0, 0, 1),
                color,
                opacity,
            );
            CameraControlGizmo2DPainter.addPolygon(
                listRef,
                gizmoRef,
                projection,
                viewDirection,
                [
                    new Vector3Dd(ri * c0, ri * s0, z0),
                    new Vector3Dd(ri * c1, ri * s1, z0),
                    new Vector3Dd(re * c1, re * s1, z0),
                    new Vector3Dd(re * c0, re * s0, z0),
                ],
                new Vector3Dd(0, 0, -1),
                color,
                opacity,
            );
            // Walls
            CameraControlGizmo2DPainter.addPolygon(
                listRef,
                gizmoRef,
                projection,
                viewDirection,
                [
                    new Vector3Dd(re * c0, re * s0, z0),
                    new Vector3Dd(re * c1, re * s1, z0),
                    new Vector3Dd(re * c1, re * s1, z1),
                    new Vector3Dd(re * c0, re * s0, z1),
                ],
                new Vector3Dd(cm, sm, 0),
                color,
                opacity,
            );
            CameraControlGizmo2DPainter.addPolygon(
                listRef,
                gizmoRef,
                projection,
                viewDirection,
                [
                    new Vector3Dd(ri * c1, ri * s1, z0),
                    new Vector3Dd(ri * c0, ri * s0, z0),
                    new Vector3Dd(ri * c0, ri * s0, z1),
                    new Vector3Dd(ri * c1, ri * s1, z1),
                ],
                new Vector3Dd(-cm, -sm, 0),
                color,
                opacity,
            );
        }
    }
}
