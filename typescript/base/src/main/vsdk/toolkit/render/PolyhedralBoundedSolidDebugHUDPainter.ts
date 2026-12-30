import { ColorRgb } from "../common/color/ColorRgb.js";
import { VSDK } from "../common/VSDK.js";
import type { Matrix4x4d } from "../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
import { Vector4Dd } from "../mathCore/linealAlgebra/Vector4Dd.js";
import type { Camera } from "../environment/camera/Camera.js";
import { Ray } from "../environment/geometry/element/Ray.js";
import type { PolyhedralBoundedSolid } from "../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import {
    PolyhedralBoundedSolidNumericPolicy,
    type ToleranceContext,
} from "../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import type { _PolyhedralBoundedSolidFace } from "../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidVertex } from "../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { Gizmo2DDrawList } from "./gizmo/Gizmo2DDrawList.js";

/** Java's private nested `VertexLabelGroup`. */
class VertexLabelGroup {
    /// ARENA: vertex of the solid's `verticesList`; released with the solid
    private readonly vertices: _PolyhedralBoundedSolidVertex[] = [];
    private readonly projectedPositions: Vector3Dd[] = [];

    /// ARENA: `vertexRef`: vertex of the solid's `verticesList`; released with the solid
    public constructor(
        vertexRef: _PolyhedralBoundedSolidVertex,
        private readonly projectedPosition: Vector3Dd,
    ) {
        this.add(vertexRef, projectedPosition);
    }

    /// ARENA (return): elements are vertices of the solid painted; released with that solid
    public getVertices(): _PolyhedralBoundedSolidVertex[] {
        return this.vertices;
    }

    public getProjectedPosition(): Vector3Dd {
        return this.projectedPosition;
    }

    /// ARENA: `vertexRef`: vertex of the solid's `verticesList`; released with the solid
    public add(vertexRef: _PolyhedralBoundedSolidVertex, projectedPosition: Vector3Dd): void {
        this.vertices.push(vertexRef);
        this.projectedPositions.push(projectedPosition);
    }

    /// BORROW: `vertexRef`: valid during the call
    public containsCloseVertex(
        vertexRef: _PolyhedralBoundedSolidVertex,
        projectedPosition: Vector3Dd,
        spatialTolerance: number,
    ): boolean {
        const spatialToleranceSquared: number = spatialTolerance * spatialTolerance;
        const viewportToleranceSquared: number =
            PolyhedralBoundedSolidDebugHUDPainter.VERTEX_LABEL_GROUPING_PIXELS *
            PolyhedralBoundedSolidDebugHUDPainter.VERTEX_LABEL_GROUPING_PIXELS;

        for (let i = 0; i < this.vertices.length; i++) {
            if (
                PolyhedralBoundedSolidDebugHUDPainter.distanceSquared3D(
                    this.vertices[i]!.getPosition(),
                    vertexRef.getPosition(),
                ) <= spatialToleranceSquared
            ) {
                return true;
            }
            if (
                PolyhedralBoundedSolidDebugHUDPainter.distanceSquared2D(
                    this.projectedPositions[i]!,
                    projectedPosition,
                ) <= viewportToleranceSquared
            ) {
                return true;
            }
        }
        return false;
    }
}

/**
Port of `vsdk.toolkit.render.PolyhedralBoundedSolidDebugHUDPainter`.

Labels of the debugger of `PolyhedralBoundedSolid`s over a viewport, as a
`Gizmo2DDrawList` that every adapter draws with its 2D draw list renderer:

- The id of the selected face, at the middle of its projection
  (`paintSelectedFaceLabel`).
- The ids of the vertices (`paintDebugVertexLabels`), grouping the ones
  that are close to each other in one label and leaving out the ones the
  solid hides (tested with a ray from the camera).
*/
export class PolyhedralBoundedSolidDebugHUDPainter {
    public static readonly FACE_LABEL_COLOR = new ColorRgb(0, 1, 1);
    public static readonly VERTEX_LABEL_COLOR = new ColorRgb(1, 1, 1);
    /// Distance, in pixels, from a vertex to its label, along x and y
    public static readonly VERTEX_LABEL_OFFSET = 4;
    /// Vertices whose projections are closer than this, in pixels, share a
    /// label
    public static readonly VERTEX_LABEL_GROUPING_PIXELS = 18.0;
    private static readonly SCREEN_DISTANCE_DELTA = 1.0;

    private constructor() {}

    /**
    Adds the label of a face: its id, in `FACE_LABEL_COLOR`, at the average
    of the projections of its vertices inside the view volume. Nothing is
    added for an index out of the faces of the solid, or a face with no
    vertex inside the view volume.
    @param outRef list receiving the label, in pixels of the viewport from its
    upper left corner
    @param solidRef solid the face belongs to
    @param faceIndex index of the face in the list of faces of the solid
    @param cameraRef camera that views the solid
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param fontSize size of the font of the label, in pixels
    */
    /// BORROW: `outRef`, `solidRef`, `cameraRef`: valid during the call
    public static paintSelectedFaceLabel(
        outRef: Gizmo2DDrawList | null,
        solidRef: PolyhedralBoundedSolid | null,
        faceIndex: number,
        cameraRef: Camera | null,
        viewportWidth: number,
        viewportHeight: number,
        fontSize: number,
    ): void {
        if (
            outRef === null ||
            solidRef === null ||
            solidRef.getPolygonsList() === null ||
            faceIndex < 0 ||
            faceIndex >= solidRef.getPolygonsList().size()
        ) {
            return;
        }

        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const faceRef: _PolyhedralBoundedSolidFace = solidRef.getPolygonsList().get(faceIndex)!;
        const projectedVertices: Vector3Dd[] = PolyhedralBoundedSolidDebugHUDPainter.collectProjectedFaceVertices(
            faceRef,
            cameraRef,
            viewportWidth,
            viewportHeight,
        );
        if (projectedVertices.length === 0) {
            return;
        }

        const projectedMidpoint: Vector3Dd =
            PolyhedralBoundedSolidDebugHUDPainter.averageProjectedPosition(projectedVertices);
        outRef.addOverlayLabel(
            PolyhedralBoundedSolidDebugHUDPainter.javaRound(projectedMidpoint.x()),
            PolyhedralBoundedSolidDebugHUDPainter.javaRound(projectedMidpoint.y()),
            String(faceRef.getId()),
            PolyhedralBoundedSolidDebugHUDPainter.FACE_LABEL_COLOR,
            fontSize,
            Gizmo2DDrawList.Alignment.LOWER_LEFT,
        );
    }

    /**
    Adds the labels of the vertices of a solid, in `VERTEX_LABEL_COLOR`:
    the vertices that are close to each other (in space or in the viewport)
    share one label with their ids, `VERTEX_LABEL_OFFSET` pixels to the right
    and below the projection of the first one of them, and only the vertices
    not hidden by the solid are listed.
    @param outRef list receiving the labels, in pixels of the viewport from its
    upper left corner
    @param solidRef the solid
    @param cameraRef camera that views the solid
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param fontSize size of the font of the labels, in pixels
    */
    /// BORROW: `outRef`, `solidRef`, `cameraRef`: valid during the call
    public static paintDebugVertexLabels(
        outRef: Gizmo2DDrawList | null,
        solidRef: PolyhedralBoundedSolid | null,
        cameraRef: Camera | null,
        viewportWidth: number,
        viewportHeight: number,
        fontSize: number,
    ): void {
        if (outRef === null || solidRef === null || solidRef.getVerticesList() === null) {
            return;
        }

        const vertexGroups: VertexLabelGroup[] = PolyhedralBoundedSolidDebugHUDPainter.buildVertexGroups(
            solidRef,
            cameraRef,
            viewportWidth,
            viewportHeight,
        );

        for (let i = 0; i < vertexGroups.length; i++) {
            const group: VertexLabelGroup = vertexGroups[i]!;
            const visibleVertices: _PolyhedralBoundedSolidVertex[] =
                PolyhedralBoundedSolidDebugHUDPainter.filterVisibleVertices(group.getVertices(), solidRef, cameraRef);

            if (visibleVertices.length !== 0) {
                outRef.addOverlayLabel(
                    PolyhedralBoundedSolidDebugHUDPainter.javaRound(group.getProjectedPosition().x()) +
                        PolyhedralBoundedSolidDebugHUDPainter.VERTEX_LABEL_OFFSET,
                    PolyhedralBoundedSolidDebugHUDPainter.javaRound(group.getProjectedPosition().y()) +
                        PolyhedralBoundedSolidDebugHUDPainter.VERTEX_LABEL_OFFSET,
                    PolyhedralBoundedSolidDebugHUDPainter.buildVertexIdsLabel(visibleVertices),
                    PolyhedralBoundedSolidDebugHUDPainter.VERTEX_LABEL_COLOR,
                    fontSize,
                    Gizmo2DDrawList.Alignment.LOWER_LEFT,
                );
            }
        }
    }

    /// BORROW: `solidRef`, `cameraRef`: valid during the call
    private static buildVertexGroups(
        solidRef: PolyhedralBoundedSolid,
        cameraRef: Camera | null,
        viewportWidth: number,
        viewportHeight: number,
    ): VertexLabelGroup[] {
        const vertexGroups: VertexLabelGroup[] = [];
        const numericContext: ToleranceContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        const spatialTolerance: number =
            numericContext.bigEpsilon() * PolyhedralBoundedSolidDebugHUDPainter.SCREEN_DISTANCE_DELTA;

        for (let i = 0; i < solidRef.getVerticesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const vertexRef: _PolyhedralBoundedSolidVertex = solidRef.getVerticesList().get(i)!;
            const projectedPosition: Vector3Dd | null = PolyhedralBoundedSolidDebugHUDPainter.projectVertexToViewport(
                vertexRef.getPosition(),
                cameraRef,
                viewportWidth,
                viewportHeight,
            );

            if (projectedPosition === null) {
                continue;
            }
            /// BORROW: result of `PolyhedralBoundedSolidDebugHUDPainter.findVertexGroup`; valid in this function
            const groupRef: VertexLabelGroup | null = PolyhedralBoundedSolidDebugHUDPainter.findVertexGroup(
                vertexGroups,
                vertexRef,
                projectedPosition,
                spatialTolerance,
            );
            if (groupRef === null) {
                vertexGroups.push(new VertexLabelGroup(vertexRef, projectedPosition));
            } else {
                groupRef.add(vertexRef, projectedPosition);
            }
        }
        return vertexGroups;
    }

    /// BORROW: `vertexRef`: valid during the call
    /// BORROW (return): `groupRef`
    private static findVertexGroup(
        vertexGroups: VertexLabelGroup[],
        vertexRef: _PolyhedralBoundedSolidVertex,
        projectedPosition: Vector3Dd,
        spatialTolerance: number,
    ): VertexLabelGroup | null {
        for (let i = 0; i < vertexGroups.length; i++) {
            /// BORROW: element of `vertexGroups`; valid in this function
            const groupRef: VertexLabelGroup = vertexGroups[i]!;
            if (groupRef.containsCloseVertex(vertexRef, projectedPosition, spatialTolerance)) {
                return groupRef;
            }
        }
        return null;
    }

    /// BORROW: `faceRef`, `cameraRef`: valid during the call
    private static collectProjectedFaceVertices(
        faceRef: _PolyhedralBoundedSolidFace,
        cameraRef: Camera | null,
        viewportWidth: number,
        viewportHeight: number,
    ): Vector3Dd[] {
        const projected: Vector3Dd[] = [];
        // Java's LinkedHashSet<Integer>: only membership is observed.
        const visitedVertexIds = new Set<number>();

        for (let i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(i);
            if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
                continue;
            }

            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const startRef: _PolyhedralBoundedSolidHalfEdge = loopRef.getBoundaryStartHalfEdge()!;
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge | null = startRef;
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
                const vertexRef: _PolyhedralBoundedSolidVertex | null = heRef!.getStartingVertex();
                if (vertexRef !== null && !visitedVertexIds.has(vertexRef.getId())) {
                    visitedVertexIds.add(vertexRef.getId());
                    if (vertexRef.getPosition() !== null) {
                        const projectedVertex: Vector3Dd | null =
                            PolyhedralBoundedSolidDebugHUDPainter.projectVertexToViewport(
                                vertexRef.getPosition(),
                                cameraRef,
                                viewportWidth,
                                viewportHeight,
                            );
                        if (projectedVertex !== null) {
                            projected.push(projectedVertex);
                        }
                    }
                }
                heRef = heRef!.next();
            } while (heRef !== startRef);
        }
        return projected;
    }

    /// BORROW: `cameraRef`: valid during the call
    private static projectVertexToViewport(
        worldPosition: Vector3Dd | null,
        cameraRef: Camera | null,
        viewportWidth: number,
        viewportHeight: number,
    ): Vector3Dd | null {
        if (worldPosition === null || cameraRef === null) {
            return null;
        }

        const projection: Matrix4x4d = cameraRef.calculateProjectionMatrix();
        const clip: Vector4Dd = projection.multiply(
            new Vector4Dd(worldPosition.x(), worldPosition.y(), worldPosition.z(), 1.0),
        );
        if (Math.abs(clip.w()) <= VSDK.EPSILON) {
            return null;
        }

        const ndcX: number = clip.x() / clip.w();
        const ndcY: number = clip.y() / clip.w();
        const ndcZ: number = clip.z() / clip.w();
        if (ndcX < -1.0 || ndcX > 1.0 || ndcY < -1.0 || ndcY > 1.0 || ndcZ < -1.0 || ndcZ > 1.0) {
            return null;
        }

        const width: number = Math.max(1, viewportWidth);
        const height: number = Math.max(1, viewportHeight);
        const x: number = (ndcX + 1.0) * 0.5 * width;
        const y: number = height - (ndcY + 1.0) * 0.5 * height;
        const z: number = (ndcZ + 1.0) * 0.5;
        return new Vector3Dd(x, y, z);
    }

    /// BORROW: `solidRef`, `cameraRef`: valid during the call
    private static filterVisibleVertices(
        vertices: _PolyhedralBoundedSolidVertex[],
        solidRef: PolyhedralBoundedSolid,
        cameraRef: Camera | null,
    ): _PolyhedralBoundedSolidVertex[] {
        const visibleVertices: _PolyhedralBoundedSolidVertex[] = [];

        for (let i = 0; i < vertices.length; i++) {
            /// BORROW: element of `vertices`; valid in this function
            const vertexRef: _PolyhedralBoundedSolidVertex = vertices[i]!;
            const isVisible: boolean = PolyhedralBoundedSolidDebugHUDPainter.isVertexLabelVisible(
                vertexRef,
                solidRef,
                cameraRef,
            );
            if (isVisible) {
                visibleVertices.push(vertexRef);
            }
        }
        return visibleVertices;
    }

    /// BORROW: `vertexRef`, `solidRef`, `cameraRef`: valid during the call
    private static isVertexLabelVisible(
        vertexRef: _PolyhedralBoundedSolidVertex | null,
        solidRef: PolyhedralBoundedSolid,
        cameraRef: Camera | null,
    ): boolean {
        if (vertexRef === null || vertexRef.getPosition() === null || cameraRef === null) {
            return true;
        }

        const visibilityRay = new Ray(
            cameraRef.getPosition(),
            vertexRef.getPosition().subtract(cameraRef.getPosition()),
        );
        const vertexRayT: number = vertexRef
            .getPosition()
            .subtract(visibilityRay.getOrigin())
            .dotProduct(visibilityRay.getDirection());
        if (vertexRayT <= VSDK.EPSILON) {
            return true;
        }

        const numericContext: ToleranceContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        const closestPointOnRay: Vector3Dd = visibilityRay
            .getOrigin()
            .add(visibilityRay.getDirection().multiply(vertexRayT));
        if (closestPointOnRay.subtract(vertexRef.getPosition()).length() >= numericContext.bigEpsilon()) {
            return true;
        }

        /// OWN: released at the end of this function
        const hit: Ray | null = solidRef.doIntersectionFirstHit(visibilityRay);
        if (hit === null) {
            return true;
        }

        return !(vertexRayT - hit.getT() >= numericContext.bigEpsilon());
    }

    private static averageProjectedPosition(projectedVertices: Vector3Dd[]): Vector3Dd {
        let sx = 0.0;
        let sy = 0.0;
        let sz = 0.0;

        for (let i = 0; i < projectedVertices.length; i++) {
            const p: Vector3Dd = projectedVertices[i]!;
            sx += p.x();
            sy += p.y();
            sz += p.z();
        }

        const n: number = projectedVertices.length;
        return new Vector3Dd(sx / n, sy / n, sz / n);
    }

    public static distanceSquared3D(a: Vector3Dd, b: Vector3Dd): number {
        const dx: number = a.x() - b.x();
        const dy: number = a.y() - b.y();
        const dz: number = a.z() - b.z();

        return dx * dx + dy * dy + dz * dz;
    }

    public static distanceSquared2D(a: Vector3Dd, b: Vector3Dd): number {
        const dx: number = a.x() - b.x();
        const dy: number = a.y() - b.y();

        return dx * dx + dy * dy;
    }

    private static buildVertexIdsLabel(vertices: _PolyhedralBoundedSolidVertex[]): string {
        let label = "";

        for (let i = 0; i < vertices.length; i++) {
            if (i > 0) {
                label += ", ";
            }
            label += vertices[i]!.getId();
        }
        return label;
    }

    /** `(int)Math.round(double)`: rounds half up, as `Math.round` does. */
    private static javaRound(value: number): number {
        return Math.floor(value + 0.5) | 0;
    }
}
