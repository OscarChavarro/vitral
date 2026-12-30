/**
Scratch renderer routines. Used for handling intra-cluster visibility
with a Z-buffer visibility algorithm in software
*/

package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.ScratchVisibilityWorkspace;
import vsdk.toolkit.render.raster.polygonScanConverter.PolygonVisibilityBuffer;
import vsdk.toolkit.render.raster.polygonScanConverter.RasterRectangle2D;

/**
Every operation works on the scratch workspace it is given, the solver's or a
parallel Jacobi worker's, and reads the solver state only
*/
public class ScratchVisibilityStrategy {
    /**
    Returns the box of the transformed corners of sourceBoundingBox, enlarged by
    epsilon times its extent on each axis (AxisAlignedBoundingBox is an immutable
    value, so the result is returned instead of written through a pointer)
    */
    private static AxisAlignedBoundingBox transformBoundingBox(
        AxisAlignedBoundingBox sourceBoundingBox,
        Matrix4x4d transform,
        double epsilon) {
        Vector3Dd[] corners = new Vector3Dd[8];
        for (int i = 0; i < 8; i++) {
            corners[i] = new Vector3Dd();
        }
        sourceBoundingBox.corners(corners);

        AxisAlignedBoundingBox transformedBoundingBox = AxisAlignedBoundingBox.empty();
        for (int i = 0; i < 8; i++) {
            // The corners are points: the translation applies too, as in the
            // TRANSFORM_POINT_3D of RenderPark's BoundsTransform
            corners[i] = transform.multiply(corners[i]);
            transformedBoundingBox = transformedBoundingBox.expandedBy(corners[i]);
        }

        final double xDelta = transformedBoundingBox.extent(0) * epsilon;
        final double yDelta = transformedBoundingBox.extent(1) * epsilon;
        final double zDelta = transformedBoundingBox.extent(2) * epsilon;
        Vector3Dd minPoint = transformedBoundingBox.getMin();
        Vector3Dd maxPoint = transformedBoundingBox.getMax();
        minPoint = minPoint.withX(minPoint.x() - (xDelta));
        minPoint = minPoint.withY(minPoint.y() - (yDelta));
        minPoint = minPoint.withZ(minPoint.z() - (zDelta));
        maxPoint = maxPoint.withX(maxPoint.x() + (xDelta));
        maxPoint = maxPoint.withY(maxPoint.y() + (yDelta));
        maxPoint = maxPoint.withZ(maxPoint.z() + (zDelta));

        return AxisAlignedBoundingBox.empty().expandedBy(minPoint).expandedBy(maxPoint);
    }

    /**
    Transforms the eye point to the origin and rotates so that the centre lies
    on the negative Z axis and the up direction on the positive Y axis (Y up,
    X right, Z towards the viewer)
    */
    private static Matrix4x4d lookAtMatrix(Vector3Dd eye, Vector3Dd centre, Vector3Dd up, double epsilon) {
        final Vector3Dd Z = eye.subtract(centre).normalized(epsilon); // Z positions towards viewer
        final Vector3Dd X = up.crossProduct(Z).normalized(epsilon); // X positions right
        final Vector3Dd Y = Z.crossProduct(X); // Y positions up
        final double[][] orientation = {
            {X.x(), X.y(), X.z(), 0.0},
            {Y.x(), Y.y(), Y.z(), 0.0},
            {Z.x(), Z.y(), Z.z(), 0.0},
            {0.0, 0.0, 0.0, 1.0}
        };
        // Translate the eye to the origin, then orient
        return new Matrix4x4d(orientation).multiply(new Matrix4x4d().translation(eye.multiply(-1.0)));
    }

    /**
    Orthogonal projection of a bounding box in eye coordinates (eye looking down -Z)
    */
    private static Matrix4x4d projectionMatrixFromBoundingBox(AxisAlignedBoundingBox boundingBox) {
        return new Matrix4x4d().orthogonalProjection(
            boundingBox.getMin().x(),
            boundingBox.getMax().x(),
            boundingBox.getMin().y(),
            boundingBox.getMax().y(),
            -boundingBox.getMax().z(),
            -boundingBox.getMin().z()
        );
    }

    /**
Create a scratch software renderer for various operations on clusters; it
replaces the one of the state, if any
*/
    /// BORROW: `galerkinStateRef`: valid during the call.
    public static void scratchInit(GalerkinState galerkinStateRef) {
        scratchTerminate(galerkinStateRef);
        galerkinStateRef.setScratchVisibilityWorkspace(new ScratchVisibilityWorkspace(galerkinStateRef.getScratchFrameBufferSize()));
    }

    /**
Terminates scratch rendering
*/
    /// BORROW: `galerkinStateRef`: valid during the call.
    public static void scratchTerminate(GalerkinState galerkinStateRef) {
        galerkinStateRef.deleteScratchVisibilityWorkspace();
    }

    /**
Sets up an orthographic projection of the cluster as
seen from the eye. Renders the element pointers to the elements
in cluster in the scratch frame buffer of the workspace and returns the bounding
box containing the size of the virtual screen. The cluster nicely fits
into the virtual screen.
Java adaptation: the C++ port returns a copy of the bounding box; here it is
the workspace's own, valid until the workspace renders again
*/
    /// ARENA: `clusterRef`: element of the `GalerkinElementTable` of the state; released with its
    /// tree by the solver.
    /// BORROW: `scratchWorkspaceRef`, `galerkinStateRef`: valid during the call.
    public static AxisAlignedBoundingBox scratchRenderElements(
        GalerkinElement clusterRef,
        Vector3Dd eye,
        ScratchVisibilityWorkspace scratchWorkspaceRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        AxisAlignedBoundingBox boundingBox = scratchWorkspaceRef.getBounds();

        if ( scratchWorkspaceRef.holdsRendering(clusterRef, eye) ) {
            return boundingBox;
        }

        // Cache previously rendered cluster and eye point in order to
        // avoid re-rendering the same situation next time
        scratchWorkspaceRef.setRendering(clusterRef, eye);

        final Vector3Dd center = clusterRef.midPoint();
        Vector3Dd up = new Vector3Dd(0.0, 0.0, 1.0);
        Vector3Dd viewDirection;

        viewDirection = center.subtract(eye);
        viewDirection = viewDirection.normalized(epsilon);
        if ( Math.abs(up.dotProduct(viewDirection)) > 1.0 - epsilon ) {
            up = new Vector3Dd(0.0, 1.0, 0.0);
        }

        final Matrix4x4d lookAt = lookAtMatrix(eye, center, up, epsilon);

        boundingBox = transformBoundingBox(clusterRef.getClusterBounds(), lookAt, epsilon);
        scratchWorkspaceRef.setBounds(boundingBox);

        PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspaceRef.getBuffer();
        final Matrix4x4d projection = projectionMatrixFromBoundingBox(boundingBox);
        scratch.setTransform(projection.multiply(lookAt));

        // Choose a viewport based on the smallest surface element in the cluster.
        int viewportSize = (int)((boundingBox.extent(0) * boundingBox.extent(1)) / clusterRef.getMinimumArea());
        if ( viewportSize < 32 ) {
            viewportSize = 32;
        }
        if ( viewportSize > scratch.getWidth() ) {
            viewportSize = scratch.getWidth();
        }
        scratch.setViewport(0, 0, viewportSize, viewportSize);
        scratch.clear();

        ScratchRenderer leafOperation = new ScratchRenderer(eye, scratch);
        ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, clusterRef, galerkinStateRef, epsilon);

        return boundingBox;
    }

    /**
After rendering element pointers in the scratch frame buffer, this routine
computes the average radiance of the virtual screen
*/
    /// BORROW: `scratchWorkspaceRef`, `galerkinStateRef`: valid during the call.
    public static ColorRgb scratchRadiance(ScratchVisibilityWorkspace scratchWorkspaceRef, GalerkinState galerkinStateRef) {
        double[] rad = {0.0, 0.0, 0.0};

        final PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspaceRef.getBuffer();
        final RasterRectangle2D viewport = scratch.getViewport();

        int nonBackground = 0;
        for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
            for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
                /// BORROW: result of `PolygonVisibilityBuffer.getSample`; valid in this method.
                final GalerkinElement elementRef = scratch.getSample(x, y);
                if ( elementRef != null ) {
                    if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL ||
                         galerkinStateRef.isJacobi() ) {
                        rad[0] += elementRef.getRadiance()[0].getR();
                        rad[1] += elementRef.getRadiance()[0].getG();
                        rad[2] += elementRef.getRadiance()[0].getB();
                    } else {
                        rad[0] += elementRef.getUnShotRadiance()[0].getR();
                        rad[1] += elementRef.getUnShotRadiance()[0].getG();
                        rad[2] += elementRef.getUnShotRadiance()[0].getB();
                    }
                    nonBackground++;
                }
            }
        }
        if ( nonBackground > 0 ) {
            final double scale = 1.0 / (double)(scratch.getViewportWidth() * scratch.getViewportHeight());
            rad[0] *= scale;
            rad[1] *= scale;
            rad[2] *= scale;
        }
        return new ColorRgb(rad[0], rad[1], rad[2]);
    }

    /** Computes the number of covered samples in the scratch viewport. */
    /// BORROW: `scratchWorkspaceRef`: valid during the call.
    public static int scratchNonBackgroundPixels(ScratchVisibilityWorkspace scratchWorkspaceRef) {
        final PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspaceRef.getBuffer();
        final RasterRectangle2D viewport = scratch.getViewport();
        int nonBackground = 0;

        for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
            for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
                if ( scratch.getSample(x, y) != null ) {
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
    /// BORROW: `scratchWorkspaceRef`, `galerkinStateRef`: valid during the call.
    public static void scratchPixelsPerElement(ScratchVisibilityWorkspace scratchWorkspaceRef, GalerkinState galerkinStateRef) {
        final PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspaceRef.getBuffer();
        final RasterRectangle2D viewport = scratch.getViewport();

        scratchWorkspaceRef.startCounting();
        // Neighbouring samples mostly show the same element: count runs of equal
        // samples and add each run to its element at once
        /// BORROW: `elementRef`; valid in this method.
        GalerkinElement runElementRef = null;
        int runLength = 0;
        for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
            for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
                /// BORROW: result of `PolygonVisibilityBuffer.getSample`; valid in this method.
                final GalerkinElement elementRef = scratch.getSample(x, y);
                if ( elementRef == runElementRef ) {
                    runLength++;
                } else {
                    addSamples(scratchWorkspaceRef, runElementRef, runLength, galerkinStateRef);
                    runElementRef = elementRef;
                    runLength = 1;
                }
            }
        }
        addSamples(scratchWorkspaceRef, runElementRef, runLength, galerkinStateRef);
    }

    /** Adds the samples of a run showing the element (none for the background) */
    /// BORROW: `scratchWorkspaceRef`, `elementRef`, `galerkinStateRef`: valid during the call.
    private static void addSamples(
        ScratchVisibilityWorkspace scratchWorkspaceRef,
        GalerkinElement elementRef,
        int samples,
        GalerkinState galerkinStateRef)
    {
        if ( elementRef == null || samples == 0 ) {
            return;
        }
        // Cluster leaves are the same top-level elements bound to the scene faces.
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
        GalerkinElement topLevelRef = galerkinStateRef.topLevelElement(elementRef.getFaceIndex());
        scratchWorkspaceRef.addSamples(topLevelRef, topLevelRef.getId(), samples);
    }

    /** Area of the virtual screen that one sample of the last rendering covers */
    /// BORROW: `scratchWorkspaceRef`: valid during the call.
    public static double scratchPixelArea(AxisAlignedBoundingBox boundingBox, ScratchVisibilityWorkspace scratchWorkspaceRef) {
        final PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspaceRef.getBuffer();
        return boundingBox.extent(0) * boundingBox.extent(1) /
            (double)(scratch.getViewportWidth() * scratch.getViewportHeight());
    }
}
