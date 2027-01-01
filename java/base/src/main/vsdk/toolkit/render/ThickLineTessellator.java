package vsdk.toolkit.render;

import java.util.Arrays;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.homogeneousPolygonClipper.HomogeneousPolygonClipper;

/**
Turns a set of segments into the triangles of lines of a given width in
pixels, for the presentations that can not draw wide lines (the core
profiles of OpenGL and WebGL accept only lines of one pixel).

Each segment is clipped in homogeneous coordinates (see
`HomogeneousPolygonClipper`), divided by w and widened in the image plane: it
becomes a rectangle of two triangles, perpendicular to its direction in
pixels, whose vertices are given in normalized device coordinates (the depth
of each end is kept, so the depth test still applies to the line).
*/
public class ThickLineTessellator
{
    private static final double MINIMUM_LENGTH_IN_PIXELS = 1.0e-9;

    private final float[] positions;
    private final float[] colors;

    /**
    @param modelViewProjection matrix that takes the positions to clip space
    @param inPositions x, y, z of the two ends of each segment
    @param inColors r, g, b of each end of each segment
    @param lineWidth width of the lines, in pixels
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public ThickLineTessellator(Matrix4x4d modelViewProjection,
                                float[] inPositions, float[] inColors,
                                double lineWidth, double viewportWidth,
                                double viewportHeight)
    {
        float[] p = new float[(inPositions.length / 6) * 18];
        float[] c = new float[p.length];
        int n = 0;
        double width = Math.max(1.0, viewportWidth);
        double height = Math.max(1.0, viewportHeight);
        double halfWidth = lineWidth / 2.0;

        for ( int i = 0; i + 5 < inPositions.length; i += 6 ) {
            Vector4Dd clip0 = modelViewProjection.multiply(new Vector4Dd(
                inPositions[i], inPositions[i + 1], inPositions[i + 2], 1.0));
            Vector4Dd clip1 = modelViewProjection.multiply(new Vector4Dd(
                inPositions[i + 3], inPositions[i + 4], inPositions[i + 5], 1.0));
            Vector4Dd[] clipped = HomogeneousPolygonClipper.clipSegment(clip0, clip1);
            if ( clipped == null ) {
                continue;
            }

            Vector4Dd ndc0 = clipped[0].dividedByW();
            Vector4Dd ndc1 = clipped[1].dividedByW();
            double dxPixels = (ndc1.x() - ndc0.x()) * width / 2.0;
            double dyPixels = (ndc1.y() - ndc0.y()) * height / 2.0;
            double lengthPixels = Math.hypot(dxPixels, dyPixels);
            if ( lengthPixels <= MINIMUM_LENGTH_IN_PIXELS ) {
                continue;
            }

            double offsetX = -dyPixels / lengthPixels * halfWidth * 2.0 / width;
            double offsetY = dxPixels / lengthPixels * halfWidth * 2.0 / height;

            // Two triangles: 0+, 0-, 1+ and 1+, 0-, 1-
            n = addVertex(p, c, n, ndc0, offsetX, offsetY, inColors, i);
            n = addVertex(p, c, n, ndc0, -offsetX, -offsetY, inColors, i);
            n = addVertex(p, c, n, ndc1, offsetX, offsetY, inColors, i + 3);
            n = addVertex(p, c, n, ndc1, offsetX, offsetY, inColors, i + 3);
            n = addVertex(p, c, n, ndc0, -offsetX, -offsetY, inColors, i);
            n = addVertex(p, c, n, ndc1, -offsetX, -offsetY, inColors, i + 3);
        }
        positions = Arrays.copyOf(p, n);
        colors = Arrays.copyOf(c, n);
    }

    private static int addVertex(float[] p, float[] c, int n, Vector4Dd ndc,
                                 double offsetX, double offsetY,
                                 float[] inColors, int colorIndex)
    {
        p[n] = (float)(ndc.x() + offsetX);
        p[n + 1] = (float)(ndc.y() + offsetY);
        p[n + 2] = (float)ndc.z();
        c[n] = inColors[colorIndex];
        c[n + 1] = inColors[colorIndex + 1];
        c[n + 2] = inColors[colorIndex + 2];
        return n + 3;
    }

    /**
    @return x, y, z of the vertices of the triangles, in normalized device
    coordinates
    */
    public float[] getPositions()
    {
        return positions;
    }

    /**
    @return r, g, b of the vertices of the triangles
    */
    public float[] getColors()
    {
        return colors;
    }
}
