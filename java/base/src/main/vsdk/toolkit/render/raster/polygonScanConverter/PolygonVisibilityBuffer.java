package vsdk.toolkit.render.raster.polygonScanConverter;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.ScreenPolygon;

/**
A single payload per sample. Depth, when enabled, belongs to this pass.

Implementation of PolygonVisibilityBuffer, generic on its Sample payload. It
does not know which payloads exist: each client module that defines one
instantiates it with its own Sample type. That keeps the dependency pointing
from the client to this package.
*/
public class PolygonVisibilityBuffer<Sample> {
    private final PolygonRasterContext context;
    private final Sample background;
    /// OWN: part of this object; released with it.
    private final Sample[] samples;

    public PolygonVisibilityBuffer(int width, int height, Sample backgroundValue) {
        this(width, height, backgroundValue, true);
    }

    @SuppressWarnings("unchecked")
    public PolygonVisibilityBuffer(int width, int height, Sample backgroundValue, boolean depthTesting) {
        context = new PolygonRasterContext(width, height, depthTesting);
        background = backgroundValue;
        // The array never leaves this class, so its erased element type is safe
        samples = (Sample[])new Object[width * height];
        clear();
    }

    public int getWidth() { return context.getWidth(); }
    public int getHeight() { return context.getHeight(); }
    public RasterRectangle2D getViewport() { return context.getViewport(); }
    public int getViewportWidth() { return context.getViewportWidth(); }
    public int getViewportHeight() { return context.getViewportHeight(); }
    public Sample getSample(int x, int y) { return samples[y * getWidth() + x]; }

    public void setViewport(int x, int y, int width, int height) { context.setViewport(x, y, width, height); }
    public void setTransform(Matrix4x4d matrix) { context.setTransform(matrix); }

    public void
    clear() {
        final RasterRectangle2D viewport = getViewport();
        /// BORROW: result of `PolygonRasterContext.getDepthBuffer`; valid in this method.
        final long[] depthRef = context.getDepthBuffer();
        for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
            final int firstSample = y * getWidth() + viewport.getMinX();
            final int endSample = firstSample + getViewportWidth();
            for ( int i = firstSample; i < endSample; i++ ) {
                samples[i] = background;
            }
            if ( depthRef != null ) {
                for ( int i = firstSample; i < endSample; i++ ) {
                    depthRef[i] = PolygonScanConverter.MAXIMUM_DEPTH;
                }
            }
        }
    }

    /// BORROW: `verticesRef`: valid during the call.
    public void
    drawPolygon(int numberOfVertices, Vector3Dd[] verticesRef, Sample value) {
        final ScreenPolygon polygon = context.projectPolygon(numberOfVertices, verticesRef);
        if ( polygon.getNumberOfVertices() == 0 ) {
            return;
        }

        /// BORROW: result of `PolygonRasterContext.getDepthBuffer`; valid in this method.
        final long[] depthRef = context.getDepthBuffer();
        if ( depthRef != null ) {
            PolygonScanConverter.scanZ(samples, depthRef, getWidth(), value, polygon, getViewport());
        } else {
            PolygonScanConverter.scanFlat(samples, getWidth(), value, polygon, getViewport());
        }
    }
}
