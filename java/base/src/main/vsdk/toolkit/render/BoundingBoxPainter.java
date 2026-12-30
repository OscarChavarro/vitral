package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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
    @param outRef sink receiving the segments
    @param minmaxRef the box
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call.
    public static void paintEdges(GizmoPrimitiveSink outRef, double[] minmaxRef)
    {
        paintEdges(outRef, minmaxRef, EDGES_COLOR, 0.0);
    }

    /**
    Adds the edges along x, then along y, then along z, with a color and a
    depth bias.
    @param outRef sink receiving the segments
    @param minmaxRef the box
    @param color color of the edges (i.e.
    `RendererConfiguration.getBoundingVolumeColor()`)
    @param depthBias depth bias of the edges (see
    `GizmoPrimitiveSink.addSegment`)
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call.
    public static void paintEdges(GizmoPrimitiveSink outRef, double[] minmaxRef,
                                  ColorRgb color, double depthBias)
    {
        if ( outRef == null || minmaxRef == null || minmaxRef.length < 6 ) {
            return;
        }
        double x0 = minmaxRef[0];
        double y0 = minmaxRef[1];
        double z0 = minmaxRef[2];
        double x1 = minmaxRef[3];
        double y1 = minmaxRef[4];
        double z1 = minmaxRef[5];

        addEdge(outRef, color, depthBias, x0, y0, z0, x1, y0, z0);
        addEdge(outRef, color, depthBias, x0, y0, z1, x1, y0, z1);
        addEdge(outRef, color, depthBias, x0, y1, z0, x1, y1, z0);
        addEdge(outRef, color, depthBias, x0, y1, z1, x1, y1, z1);

        addEdge(outRef, color, depthBias, x0, y0, z0, x0, y1, z0);
        addEdge(outRef, color, depthBias, x1, y0, z0, x1, y1, z0);
        addEdge(outRef, color, depthBias, x0, y0, z1, x0, y1, z1);
        addEdge(outRef, color, depthBias, x1, y0, z1, x1, y1, z1);

        addEdge(outRef, color, depthBias, x0, y0, z0, x0, y0, z1);
        addEdge(outRef, color, depthBias, x1, y0, z0, x1, y0, z1);
        addEdge(outRef, color, depthBias, x0, y1, z0, x0, y1, z1);
        addEdge(outRef, color, depthBias, x1, y1, z0, x1, y1, z1);
    }

    /// BORROW: `outRef`: valid during the call.
    private static void addEdge(GizmoPrimitiveSink outRef, ColorRgb color,
                                double depthBias, double ax, double ay,
                                double az, double bx, double by, double bz)
    {
        outRef.addSegment(new Vector3Dd(ax, ay, az), new Vector3Dd(bx, by, bz),
            color, 1.0, depthBias);
    }

    /**
    Adds the lines of the corners of the selection mark (see
    `SelectionCorners.buildSegments(double[])`).
    @param outRef sink receiving the segments
    @param minmaxRef the box
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call.
    public static void paintSelectionCorners(GizmoPrimitiveSink outRef,
                                             double[] minmaxRef)
    {
        paintSelectionCorners(outRef, minmaxRef, 0.0);
    }

    /**
    Adds the lines of the corners of the selection mark, with a depth bias.
    @param outRef sink receiving the segments
    @param minmaxRef the box
    @param depthBias depth bias of the lines (see
    `GizmoPrimitiveSink.addSegment`)
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call.
    public static void paintSelectionCorners(GizmoPrimitiveSink outRef,
                                             double[] minmaxRef,
                                             double depthBias)
    {
        if ( outRef == null ) {
            return;
        }
        Vector3Dd[] segments = SelectionCorners.buildSegments(minmaxRef);
        ColorRgb c = SelectionCorners.getDefaultColor();

        for ( int i = 0; i + 1 < segments.length; i += 2 ) {
            outRef.addSegment(segments[i], segments[i + 1], c, 1.0, depthBias);
        }
    }
}
