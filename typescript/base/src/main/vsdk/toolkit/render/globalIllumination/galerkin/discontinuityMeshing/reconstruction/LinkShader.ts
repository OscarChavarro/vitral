import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { GalerkinVisibilityQuery } from "../../shaftCulling/GalerkinVisibilityQuery.js";
import { ShadowRegions } from "../discontinuities/ShadowRegions.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";
import type { WorkerScratch } from "../solver/WorkerScratch.js";
import { PointFormFactor } from "../transport/PointFormFactor.js";
import { TriangleFormFactor } from "../transport/TriangleFormFactor.js";
import { VisibilityClassifier } from "../transport/VisibilityClassifier.js";

/**
The radiance at a node of the local mesh ([LISC1993] section 6, figure 5):
- A: the radiance of the leaf element that contains the node, averaged over
  the leaves that share it when it lies on their boundary;
- B: E + rho sum, over the links of the leaf containing the node and of its
  ancestors, of the analytic point form factor to the link's source element
  times the visible fraction of the link times the source radiance;
- D: B, with the visibility of the links that may be partial and whose
  source is on a source polygon taken at the node from the shadow regions
  of that polygon: 1 outside its penumbra, 0 in its umbra, and in the
  penumbra (or on a region boundary) recomputed with shadow rays to
  stratified points of the source element.
Reads only data that the solve no longer changes. Stateless.
*/
export class LinkShader {
    // Stratified points of method D: the centroids of the 16 triangles of a 4 x 4 subdivision
    private static readonly STRATIFICATION = 4;
    // Source polygons whose class at a node is remembered while shading it
    private static readonly NODE_CLASS_CACHE = 8;

    private constructor() {}

    /// ARENA: `elementRef`: element of the tree of its `PatchMesh`; released with the patch mesh
    /// BORROW: `leavesRef`: valid during the call
    private static collectLeaves(
        elementRef: TriangleElement,
        point: Vector2Dd,
        tolerance: number,
        leavesRef: TriangleElement[],
    ): void {
        if (!elementRef.contains(point, tolerance)) {
            return;
        }
        if (elementRef.isLeaf()) {
            leavesRef.push(elementRef);
            return;
        }
        for (let i = 0; i < elementRef.getNumberOfChildren(); i++) {
            LinkShader.collectLeaves(elementRef.getChild(i), point, tolerance, leavesRef);
        }
    }

    /// BORROW: `receiverRef`, `sourceRef`, `visibilityQueryRef`, `scratchRef`: valid during the call
    private static nodeVisibility(
        point: Vector3Dd,
        receiverRef: TriangleElement,
        sourceRef: TriangleElement,
        visibilityQueryRef: GalerkinVisibilityQuery,
        scratchRef: WorkerScratch,
        epsilon: number,
    ): number {
        let visible = 0;
        let total = 0;
        const step = 1.0 / LinkShader.STRATIFICATION;
        for (let i = 0; i < LinkShader.STRATIFICATION; i++) {
            for (let j = 0; i + j < LinkShader.STRATIFICATION; j++) {
                // Upward sub-triangle (i, j), (i + 1, j), (i, j + 1) and, but on the last diagonal, its downward neighbor
                for (let k = 0; k < 2; k++) {
                    if (k === 1 && i + j === LinkShader.STRATIFICATION - 1) {
                        continue;
                    }
                    const u = k === 0 ? (i + 1.0 / 3.0) * step : (i + 2.0 / 3.0) * step;
                    const v = k === 0 ? (j + 1.0 / 3.0) * step : (j + 2.0 / 3.0) * step;
                    total++;
                    if (
                        TriangleFormFactor.unoccluded(
                            point,
                            sourceRef.spacePointAt(u, v),
                            receiverRef,
                            sourceRef,
                            visibilityQueryRef,
                            scratchRef,
                            epsilon,
                        )
                    ) {
                        visible++;
                    }
                }
            }
        }
        return total > 0 ? visible / total : 1.0;
    }

    /**
    @param leafRef the leaf of the node, for methods B and D
    @param recomputeVisibility for method D: whether the source polygons
    have shadow regions (the solve located the events)
    */
    /// BORROW: `meshRef`, `leafRef`, `visibilityQueryRef`, `scratchRef`: valid during the call
    public static radianceAt(
        method: LinkShader.Method,
        meshRef: PatchMesh,
        leafRef: TriangleElement,
        point: Vector2Dd,
        recomputeVisibility: boolean,
        visibilityQueryRef: GalerkinVisibilityQuery,
        scratchRef: WorkerScratch,
        epsilon: number,
    ): ColorRgb {
        if (method === LinkShader.Method.METHOD_A) {
            const leaves: TriangleElement[] = [];
            for (let i = 0; i < meshRef.getNumberOfRoots(); i++) {
                LinkShader.collectLeaves(meshRef.getRoot(i), point, meshRef.getLengthTolerance(), leaves);
            }
            if (leaves.length === 0) {
                return leafRef.getRadiance();
            }
            let sum = new ColorRgb(0.0, 0.0, 0.0);
            for (let i = 0; i < leaves.length; i++) {
                sum = sum.add(leaves[i]!.getRadiance());
            }
            return sum.multiply(1.0 / leaves.length);
        }
        const spacePoint = meshRef.getFrame().toSpace(point);
        const normal = meshRef.getFrame().getNormal();
        // Method D: the class of the node in the shadow regions of each source
        // polygon met, so that only a node in a penumbra traces shadow rays
        const classifiedPolygon: number[] = [];
        const polygonClass: ShadowRegions.Visibility[] = [];
        let classifiedPolygons = 0;
        /// ARENA: result of `PatchMesh.getClusterNode`; valid in this function
        const clusterNodeRef = meshRef.getClusterNode();
        let received = clusterNodeRef !== null ? clusterNodeRef.getAccumulatedReceived() : new ColorRgb();
        /// BORROW: parameter `leafRef`, result of `TriangleElement.getParent`; valid in this function
        for (
            let elementRef: TriangleElement | null = leafRef;
            elementRef !== null;
            elementRef = elementRef.getParent()
        ) {
            received = received.add(elementRef.getClusterReceived());
            for (let i = 0; i < elementRef.getNumberOfLinks(); i++) {
                /// BORROW: result of `TriangleElement.getLink`; valid in this function
                const linkRef = elementRef.getLink(i);
                /// BORROW: result of `TriangleLink.getSource`; valid in this function
                const sourceRef = linkRef.getSource();
                const corners: Vector3Dd[] = [];
                for (let k = 0; k < 3; k++) {
                    corners.push(sourceRef.getSpaceVertex(k));
                }
                const formFactor = PointFormFactor.toTriangle(
                    spacePoint,
                    normal,
                    corners,
                    sourceRef.getMesh().getFrame().getNormal(),
                );
                if (formFactor <= 0.0) {
                    continue;
                }
                let visibility = linkRef.getVisibleFraction();
                if (linkRef.getVisibility() === ShadowRegions.Visibility.VISIBLE) {
                    visibility = 1.0;
                } else if (
                    method === LinkShader.Method.METHOD_D &&
                    recomputeVisibility &&
                    sourceRef.getMesh().getSourcePolygonIndex() >= 0
                ) {
                    const sourcePolygon = sourceRef.getMesh().getSourcePolygonIndex();
                    let c = 0;
                    while (c < classifiedPolygons && classifiedPolygon[c] !== sourcePolygon) {
                        c++;
                    }
                    let nodeClass: ShadowRegions.Visibility;
                    if (c < classifiedPolygons) {
                        nodeClass = polygonClass[c]!;
                    } else {
                        nodeClass = VisibilityClassifier.classifyPoint(meshRef, sourceRef.getMesh(), point);
                        if (classifiedPolygons < LinkShader.NODE_CLASS_CACHE) {
                            classifiedPolygon[classifiedPolygons] = sourcePolygon;
                            polygonClass[classifiedPolygons] = nodeClass;
                            classifiedPolygons++;
                        }
                    }
                    if (nodeClass === ShadowRegions.Visibility.VISIBLE) {
                        visibility = 1.0;
                    } else if (nodeClass === ShadowRegions.Visibility.OCCLUDED) {
                        continue;
                    } else {
                        visibility = LinkShader.nodeVisibility(
                            spacePoint,
                            elementRef,
                            sourceRef,
                            visibilityQueryRef,
                            scratchRef,
                            epsilon,
                        );
                    }
                }
                received = received.addScaled(formFactor * visibility, sourceRef.getRadiance());
            }
        }
        return meshRef.getSelfEmittedRadiance().add(meshRef.getReflectance().multiply(received));
    }
}

export namespace LinkShader {
    export enum Method {
        METHOD_A = 0,
        METHOD_B = 1,
        METHOD_D = 2,
    }
}
