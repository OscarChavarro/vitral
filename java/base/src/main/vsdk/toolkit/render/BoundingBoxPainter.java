package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.gizmo.GizmoPrimitiveSink;

/**
Presentations of a bounding box (as given by `Geometry.getMinMax()`:
minimum x, y, z followed by maximum x, y, z), shared by every adapter that
draws them, as one pixel wide segments in the space of the box:

- Its twelve edges (`paintEdges`), in `EDGES_COLOR`.
- The mark of a selected object (`paintSelectionCorners`): the lines at its
  corners built by `SelectionCorners`, in its default color.

Nothing is added for a missing or incomplete box.
*/
public final class BoundingBoxPainter
{
    public static final ColorRgb EDGES_COLOR = new ColorRgb(1, 1, 0);

    private BoundingBoxPainter()
    {
    }

    /**
    Adds the edges along x, then along y, then along z.
    @param out sink receiving the segments
    @param minmax the box
    */
    public static void paintEdges(GizmoPrimitiveSink out, double[] minmax)
    {
        paintEdges(out, minmax, EDGES_COLOR, 0.0);
    }

    /**
    Adds the edges along x, then along y, then along z, with a color and a
    depth bias.
    @param out sink receiving the segments
    @param minmax the box
    @param color color of the edges (i.e.
    `RendererConfiguration.getBoundingVolumeColor()`)
    @param depthBias depth bias of the edges (see
    `GizmoPrimitiveSink.addSegment`)
    */
    public static void paintEdges(GizmoPrimitiveSink out, double[] minmax,
                                  ColorRgb color, double depthBias)
    {
        if ( out == null || minmax == null || minmax.length < 6 ) {
            return;
        }
        double x0 = minmax[0];
        double y0 = minmax[1];
        double z0 = minmax[2];
        double x1 = minmax[3];
        double y1 = minmax[4];
        double z1 = minmax[5];

        addEdge(out, color, depthBias, x0, y0, z0, x1, y0, z0);
        addEdge(out, color, depthBias, x0, y0, z1, x1, y0, z1);
        addEdge(out, color, depthBias, x0, y1, z0, x1, y1, z0);
        addEdge(out, color, depthBias, x0, y1, z1, x1, y1, z1);

        addEdge(out, color, depthBias, x0, y0, z0, x0, y1, z0);
        addEdge(out, color, depthBias, x1, y0, z0, x1, y1, z0);
        addEdge(out, color, depthBias, x0, y0, z1, x0, y1, z1);
        addEdge(out, color, depthBias, x1, y0, z1, x1, y1, z1);

        addEdge(out, color, depthBias, x0, y0, z0, x0, y0, z1);
        addEdge(out, color, depthBias, x1, y0, z0, x1, y0, z1);
        addEdge(out, color, depthBias, x0, y1, z0, x0, y1, z1);
        addEdge(out, color, depthBias, x1, y1, z0, x1, y1, z1);
    }

    private static void addEdge(GizmoPrimitiveSink out, ColorRgb color,
                                double depthBias, double ax, double ay,
                                double az, double bx, double by, double bz)
    {
        out.addSegment(new Vector3Dd(ax, ay, az), new Vector3Dd(bx, by, bz),
            color, 1.0, depthBias);
    }

    /**
    Adds the lines of the corners of the selection mark (see
    `SelectionCorners.buildSegments(double[])`).
    @param out sink receiving the segments
    @param minmax the box
    */
    public static void paintSelectionCorners(GizmoPrimitiveSink out,
                                             double[] minmax)
    {
        paintSelectionCorners(out, minmax, 0.0);
    }

    /**
    Adds the lines of the corners of the selection mark, with a depth bias.
    @param out sink receiving the segments
    @param minmax the box
    @param depthBias depth bias of the lines (see
    `GizmoPrimitiveSink.addSegment`)
    */
    public static void paintSelectionCorners(GizmoPrimitiveSink out,
                                             double[] minmax,
                                             double depthBias)
    {
        if ( out == null ) {
            return;
        }
        Vector3Dd[] segments = SelectionCorners.buildSegments(minmax);
        ColorRgb c = SelectionCorners.getDefaultColor();

        for ( int i = 0; i + 1 < segments.length; i += 2 ) {
            out.addSegment(segments[i], segments[i + 1], c, 1.0, depthBias);
        }
    }
}
