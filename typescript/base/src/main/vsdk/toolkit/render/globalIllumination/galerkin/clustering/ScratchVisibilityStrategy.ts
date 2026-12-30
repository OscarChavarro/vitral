/**
Scratch renderer routines. Used for handling intra-cluster visibility
with a Z-buffer visibility algorithm in software
*/
import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { ScratchRenderer } from "./ScratchRenderer.js";
import { Matrix4x4d } from "../../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { ClusterTraversalStrategy } from "./ClusterTraversalStrategy.js";
import { ScratchVisibilityWorkspace } from "../hierarchicalModel/ScratchVisibilityWorkspace.js";

/**
Every operation works on the scratch workspace it is given, the solver's or a
parallel Jacobi worker's, and reads the solver state only
*/
export class ScratchVisibilityStrategy {
    private constructor() {}

    /**
    Box around the eight corners of the source box transformed as points, grown
    by epsilon times its extent on each axis. C++ writes the box through its
    pointer argument; the immutable box of the TypeScript port is returned
    */
    private static transformBoundingBox(
        sourceBoundingBox: AxisAlignedBoundingBox,
        transform: Matrix4x4d,
        epsilon: number,
    ): AxisAlignedBoundingBox {
        const corners = new Array<Vector3Dd>(8);
        for (let i = 0; i < 8; i++) {
            corners[i] = new Vector3Dd();
        }
        sourceBoundingBox.corners(corners);

        let transformedBoundingBox = AxisAlignedBoundingBox.empty();
        for (let i = 0; i < 8; i++) {
            // The corners are points: the translation applies too, as in the
            // TRANSFORM_POINT_3D of RenderPark's BoundsTransform
            corners[i] = transform.multiply(corners[i]!);
            transformedBoundingBox = transformedBoundingBox.expandedBy(corners[i]!);
        }

        const xDelta = transformedBoundingBox.extent(0) * epsilon;
        const yDelta = transformedBoundingBox.extent(1) * epsilon;
        const zDelta = transformedBoundingBox.extent(2) * epsilon;
        let minPoint = transformedBoundingBox.getMin();
        let maxPoint = transformedBoundingBox.getMax();
        minPoint = minPoint.withX(minPoint.x() - xDelta);
        minPoint = minPoint.withY(minPoint.y() - yDelta);
        minPoint = minPoint.withZ(minPoint.z() - zDelta);
        maxPoint = maxPoint.withX(maxPoint.x() + xDelta);
        maxPoint = maxPoint.withY(maxPoint.y() + yDelta);
        maxPoint = maxPoint.withZ(maxPoint.z() + zDelta);

        return AxisAlignedBoundingBox.empty().expandedBy(minPoint).expandedBy(maxPoint);
    }

    /**
    Transforms the eye point to the origin and rotates so that the centre lies
    on the negative Z axis and the up direction on the positive Y axis (Y up,
    X right, Z towards the viewer)
    */
    private static lookAtMatrix(eye: Vector3Dd, centre: Vector3Dd, up: Vector3Dd, epsilon: number): Matrix4x4d {
        const Z = eye.subtract(centre).normalized(epsilon); // Z positions towards viewer
        const X = up.crossProduct(Z).normalized(epsilon); // X positions right
        const Y = Z.crossProduct(X); // Y positions up
        const orientation = [
            [X.x(), X.y(), X.z(), 0.0],
            [Y.x(), Y.y(), Y.z(), 0.0],
            [Z.x(), Z.y(), Z.z(), 0.0],
            [0.0, 0.0, 0.0, 1.0],
        ];
        // Translate the eye to the origin, then orient
        return new Matrix4x4d(orientation).multiply(new Matrix4x4d().translation(eye.multiply(-1.0)));
    }

    /**
    Orthogonal projection of a bounding box in eye coordinates (eye looking down -Z)
    */
    private static projectionMatrixFromBoundingBox(boundingBox: AxisAlignedBoundingBox): Matrix4x4d {
        return new Matrix4x4d().orthogonalProjection(
            boundingBox.getMin().x(),
            boundingBox.getMax().x(),
            boundingBox.getMin().y(),
            boundingBox.getMax().y(),
            -boundingBox.getMax().z(),
            -boundingBox.getMin().z(),
        );
    }

    /**
    Create a scratch software renderer for various operations on clusters
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    public static scratchInit(galerkinStateRef: GalerkinState): void {
        galerkinStateRef.setScratchVisibilityWorkspace(
            new ScratchVisibilityWorkspace(galerkinStateRef.getScratchFrameBufferSize()),
        );
    }

    /**
    Terminates scratch rendering
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    public static scratchTerminate(galerkinStateRef: GalerkinState): void {
        if (galerkinStateRef.getScratchVisibilityWorkspace() !== null) {
            galerkinStateRef.setScratchVisibilityWorkspace(null);
        }
    }

    /**
    Sets up an orthographic projection of the cluster as
    seen from the eye. Renders the element pointers to the elements
    in cluster in the scratch frame buffer of the workspace and returns the bounding
    box containing the size of the virtual screen. The cluster nicely fits
    into the virtual screen.
    TypeScript: the bounding box returned is the workspace's own (C++ returns a
    copy); the box is immutable, so it stays valid after the next rendering
    */
    /// BORROW: `clusterRef`, `scratchWorkspaceRef`, `galerkinStateRef`: valid during the call
    public static scratchRenderElements(
        clusterRef: GalerkinElement,
        eye: Vector3Dd,
        scratchWorkspaceRef: ScratchVisibilityWorkspace,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): AxisAlignedBoundingBox {
        if (scratchWorkspaceRef.holdsRendering(clusterRef, eye)) {
            return scratchWorkspaceRef.getBounds();
        }

        // Cache previously rendered cluster and eye point in order to
        // avoid re-rendering the same situation next time
        scratchWorkspaceRef.setRendering(clusterRef, eye);

        const center = clusterRef.midPoint();
        let up = new Vector3Dd(0.0, 0.0, 1.0);
        let viewDirection = new Vector3Dd();

        viewDirection = center.subtract(eye);
        viewDirection = viewDirection.normalized(epsilon);
        if (globalThis.Math.abs(up.dotProduct(viewDirection)) > 1.0 - epsilon) {
            up = new Vector3Dd(0.0, 1.0, 0.0);
        }

        const lookAt = ScratchVisibilityStrategy.lookAtMatrix(eye, center, up, epsilon);

        const boundingBox = ScratchVisibilityStrategy.transformBoundingBox(
            clusterRef.getClusterBounds(),
            lookAt,
            epsilon,
        );
        scratchWorkspaceRef.setBounds(boundingBox);

        const scratch = scratchWorkspaceRef.getBuffer();
        const projection = ScratchVisibilityStrategy.projectionMatrixFromBoundingBox(boundingBox);
        scratch.setTransform(projection.multiply(lookAt));

        // Choose a viewport based on the smallest surface element in the cluster.
        let viewportSize = globalThis.Math.trunc(
            (boundingBox.extent(0) * boundingBox.extent(1)) / clusterRef.getMinimumArea(),
        );
        if (viewportSize < 32) {
            viewportSize = 32;
        }
        if (viewportSize > scratch.getWidth()) {
            viewportSize = scratch.getWidth();
        }
        scratch.setViewport(0, 0, viewportSize, viewportSize);
        scratch.clear();

        const leafOperation = new ScratchRenderer(eye, scratch);
        ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, clusterRef, galerkinStateRef, epsilon);

        return boundingBox;
    }

    /**
    After rendering element pointers in the scratch frame buffer, this routine
    computes the average radiance of the virtual screen
    */
    /// BORROW: `scratchWorkspaceRef`, `galerkinStateRef`: valid during the call
    public static scratchRadiance(
        scratchWorkspaceRef: ScratchVisibilityWorkspace,
        galerkinStateRef: GalerkinState,
    ): ColorRgbMutable {
        let rad0 = 0.0;
        let rad1 = 0.0;
        let rad2 = 0.0;

        const scratch = scratchWorkspaceRef.getBuffer();
        const viewport = scratch.getViewport();

        let nonBackground = 0;
        for (let y = viewport.getMinY(); y <= viewport.getMaxY(); y++) {
            for (let x = viewport.getMinX(); x <= viewport.getMaxX(); x++) {
                /// BORROW: result of `PolygonVisibilityBuffer.getSample`; valid in this function
                const elementRef = scratch.getSample(x, y);
                if (elementRef !== null) {
                    if (
                        galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL ||
                        galerkinStateRef.isJacobi()
                    ) {
                        const radiance = (elementRef.getRadiance() as ColorRgbMutable[])[0]!;
                        rad0 += radiance.getRed();
                        rad1 += radiance.getGreen();
                        rad2 += radiance.getBlue();
                    } else {
                        const unShotRadiance = (elementRef.getUnShotRadiance() as ColorRgbMutable[])[0]!;
                        rad0 += unShotRadiance.getRed();
                        rad1 += unShotRadiance.getGreen();
                        rad2 += unShotRadiance.getBlue();
                    }
                    nonBackground++;
                }
            }
        }
        if (nonBackground > 0) {
            const scale = 1.0 / (scratch.getViewportWidth() * scratch.getViewportHeight());
            rad0 *= scale;
            rad1 *= scale;
            rad2 *= scale;
        }
        return new ColorRgbMutable(rad0, rad1, rad2);
    }

    /** Computes the number of covered samples in the scratch viewport. */
    /// BORROW: `scratchWorkspaceRef`: valid during the call
    public static scratchNonBackgroundPixels(scratchWorkspaceRef: ScratchVisibilityWorkspace): number {
        const scratch = scratchWorkspaceRef.getBuffer();
        const viewport = scratch.getViewport();
        let nonBackground = 0;

        for (let y = viewport.getMinY(); y <= viewport.getMaxY(); y++) {
            for (let x = viewport.getMinX(); x <= viewport.getMaxX(); x++) {
                if (scratch.getSample(x, y) !== null) {
                    nonBackground++;
                }
            }
        }
        return nonBackground;
    }

    /**
    Counts, in the workspace, the samples covered by each of the solver's
    top-level surface elements in the last rendering
    */
    /// BORROW: `scratchWorkspaceRef`, `galerkinStateRef`: valid during the call
    public static scratchPixelsPerElement(
        scratchWorkspaceRef: ScratchVisibilityWorkspace,
        galerkinStateRef: GalerkinState,
    ): void {
        const scratch = scratchWorkspaceRef.getBuffer();
        const viewport = scratch.getViewport();

        scratchWorkspaceRef.startCounting();
        // Neighbouring samples mostly show the same element: count runs of equal
        // samples and add each run to its element at once
        /// BORROW: `elementRef`; valid in this function
        let runElementRef: GalerkinElement | null = null;
        let runLength = 0;
        for (let y = viewport.getMinY(); y <= viewport.getMaxY(); y++) {
            for (let x = viewport.getMinX(); x <= viewport.getMaxX(); x++) {
                /// BORROW: result of `PolygonVisibilityBuffer.getSample`; valid in this function
                const elementRef = scratch.getSample(x, y);
                if (elementRef === runElementRef) {
                    runLength++;
                } else {
                    ScratchVisibilityStrategy.addSamples(
                        scratchWorkspaceRef,
                        runElementRef,
                        runLength,
                        galerkinStateRef,
                    );
                    runElementRef = elementRef;
                    runLength = 1;
                }
            }
        }
        ScratchVisibilityStrategy.addSamples(scratchWorkspaceRef, runElementRef, runLength, galerkinStateRef);
    }

    /** Adds the samples of a run showing the element (none for the background) */
    /// BORROW: `scratchWorkspaceRef`, `elementRef`, `galerkinStateRef`: valid during the call
    private static addSamples(
        scratchWorkspaceRef: ScratchVisibilityWorkspace,
        elementRef: GalerkinElement | null,
        samples: number,
        galerkinStateRef: GalerkinState,
    ): void {
        if (elementRef === null || samples === 0) {
            return;
        }
        // Cluster leaves are the same top-level elements bound to the scene faces.
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const topLevelRef = galerkinStateRef.topLevelElement(elementRef.getFaceIndex());
        scratchWorkspaceRef.addSamples(topLevelRef, topLevelRef.getId(), samples);
    }

    /** Area of the virtual screen that one sample of the last rendering covers */
    /// BORROW: `scratchWorkspaceRef`: valid during the call
    public static scratchPixelArea(
        boundingBox: AxisAlignedBoundingBox,
        scratchWorkspaceRef: ScratchVisibilityWorkspace,
    ): number {
        const scratch = scratchWorkspaceRef.getBuffer();
        return (
            (boundingBox.extent(0) * boundingBox.extent(1)) / (scratch.getViewportWidth() * scratch.getViewportHeight())
        );
    }
}
