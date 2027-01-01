package vsdk.toolkit.render.gizmo;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.homogeneousPolygonClipper.HomogeneousPolygonClipper;

/**
Geometric stage of the 2D gizmo pipeline [FOLE1992].6: takes the world space
primitives the 3D painters of the gizmos build (triangle strips, fans,
segments, see `GizmoPrimitiveSink`), transforms them with the projection
matrix of a camera, clips them in homogeneous coordinates (see
`HomogeneousPolygonClipper`) and maps the result to the pixels of the viewport of
the camera, adding them to a `Gizmo2DDrawList`.

Pixels have the origin at the upper left corner of the viewport and grow
downwards; the viewport size is the one of the camera (see
`Camera.updateViewportResize`).
*/
public class Gizmo2DProjector implements GizmoPrimitiveSink
{
    private final Matrix4x4d projection;
    private final double width;
    private final double height;
    /// BORROW: draw list of the caller; must outlive this projector.
    private final Gizmo2DDrawList gizmo2DDrawListRef;

    /**
    @param cameraRef camera viewing the gizmo, with its viewport size updated
    @param gizmo2DDrawListRef list receiving the projected primitives
    */
    /// BORROW: `cameraRef`: valid during the call.
    /// BORROW: `gizmo2DDrawListRef`: kept in attribute `gizmo2DDrawListRef` (see its owner).
    public Gizmo2DProjector(Camera cameraRef, Gizmo2DDrawList gizmo2DDrawListRef)
    {
        this.projection = cameraRef.calculateProjectionMatrix();
        this.width = cameraRef.getViewportXSize();
        this.height = cameraRef.getViewportYSize();
        this.gizmo2DDrawListRef = gizmo2DDrawListRef;
    }

    /**
    @param projection matrix that takes the primitives to clip space
    @param width width of the viewport, in pixels
    @param height height of the viewport, in pixels
    @param gizmo2DDrawListRef list receiving the projected primitives
    */
    /// BORROW: `gizmo2DDrawListRef`: kept in attribute `gizmo2DDrawListRef` (see its owner).
    public Gizmo2DProjector(Matrix4x4d projection, double width, double height,
                            Gizmo2DDrawList gizmo2DDrawListRef)
    {
        this.projection = projection;
        this.width = width;
        this.height = height;
        this.gizmo2DDrawListRef = gizmo2DDrawListRef;
    }

    /// BORROW (return): attribute `gizmo2DDrawListRef`.
    public Gizmo2DDrawList getGizmo2DDrawList()
    {
        return gizmo2DDrawListRef;
    }

    //= Polygons ==========================================================

    /**
    Adds a simple polygon (convex or not), given by its vertices in order.
    */
    @Override
    public void addPolygon(Vector3Dd[] vertices, ColorRgb color, double opacity)
    {
        List<Vector4Dd> polygon = new ArrayList<Vector4Dd>(vertices.length + 6);

        for ( Vector3Dd v : vertices ) {
            polygon.add(projection.multiply(new Vector4Dd(v)));
        }
        polygon = HomogeneousPolygonClipper.clipPolygon(polygon);
        if ( polygon.isEmpty() ) {
            return;
        }
        int n = polygon.size();
        double[] x = new double[n];
        double[] y = new double[n];
        double depth = 0;

        for ( int i = 0; i < n; i++ ) {
            Vector4Dd ndc = polygon.get(i).dividedByW();
            x[i] = toPixelX(ndc.x());
            y[i] = toPixelY(ndc.y());
            depth += ndc.z();
        }
        gizmo2DDrawListRef.addPolygon(x, y, depth / n, color, opacity);
    }

    /**
    Adds a triangle strip, as one quad for each pair of consecutive edges (a
    strip of 4 vertices is one quad), which are drawn with fewer seams than
    its triangles.
    */
    @Override
    public void addStrip(Vector3Dd[] strip, ColorRgb color, double opacity)
    {
        for ( int i = 0; i + 3 < strip.length; i += 2 ) {
            addPolygon(new Vector3Dd[] {strip[i], strip[i + 1], strip[i + 3],
                strip[i + 2]}, color, opacity);
        }
        if ( strip.length % 2 == 1 && strip.length >= 3 ) {
            int last = strip.length - 1;
            addPolygon(new Vector3Dd[] {strip[last - 2], strip[last - 1],
                strip[last]}, color, opacity);
        }
    }

    /**
    Adds a triangle fan as its triangles (the first vertex is the center or
    apex of the fan).
    */
    @Override
    public void addFanTriangles(Vector3Dd[] fan, ColorRgb color, double opacity)
    {
        for ( int i = 1; i + 1 < fan.length; i++ ) {
            addPolygon(new Vector3Dd[] {fan[0], fan[i], fan[i + 1]}, color, opacity);
        }
    }

    /**
    Adds a planar triangle fan as one polygon (its center followed by its
    perimeter), so a translucent fan is not darker along its inner edges.
    */
    @Override
    public void addFanAsPolygon(Vector3Dd[] fan, ColorRgb color, double opacity)
    {
        if ( fan.length >= 3 ) {
            addPolygon(fan, color, opacity);
        }
    }

    /**
    Adds a list of independent triangles (3 vertices each).
    */
    @Override
    public void addTriangles(Vector3Dd[] triangles, ColorRgb color, double opacity)
    {
        for ( int i = 0; i + 2 < triangles.length; i += 3 ) {
            addPolygon(new Vector3Dd[] {triangles[i], triangles[i + 1],
                triangles[i + 2]}, color, opacity);
        }
    }

    //= Lines and points ==================================================

    /**
    Adds a segment.
    @param depthBias added to its depth (negative is towards the viewer)
    */
    @Override
    public void addSegment(Vector3Dd p0, Vector3Dd p1, ColorRgb color,
                           double lineWidth, double depthBias)
    {
        Vector4Dd[] clipped = HomogeneousPolygonClipper.clipSegment(
            projection.multiply(new Vector4Dd(p0)),
            projection.multiply(new Vector4Dd(p1)));
        if ( clipped == null ) {
            return;
        }
        Vector4Dd a = clipped[0].dividedByW();
        Vector4Dd b = clipped[1].dividedByW();
        gizmo2DDrawListRef.addLine(toPixelX(a.x()), toPixelY(a.y()), toPixelX(b.x()),
            toPixelY(b.y()), (a.z() + b.z()) / 2 + depthBias, color, lineWidth);
    }

    /**
    @param p point in world space
    @return its pixel {x, y} in the viewport, or null if it is behind the
    camera or outside of the depth range of the view volume (it may be
    outside the sides of the viewport)
    */
    public double[] projectPoint(Vector3Dd p)
    {
        Vector4Dd clip = projection.multiply(new Vector4Dd(p));

        if ( clip.w() <= VSDK.EPSILON || clip.z() < -clip.w() || clip.z() > clip.w() ) {
            return null;
        }
        Vector4Dd ndc = clip.dividedByW();
        return new double[] {toPixelX(ndc.x()), toPixelY(ndc.y())};
    }

    //=====================================================================

    private double toPixelX(double ndcX)
    {
        return (ndcX + 1.0) / 2.0 * width;
    }

    private double toPixelY(double ndcY)
    {
        return (1.0 - ndcY) / 2.0 * height;
    }
}
