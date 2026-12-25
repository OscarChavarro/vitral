package vsdk.toolkit.processing;

/** Resolution and accuracy of a SolidBoundaryTessellator mesh. */
public class SolidBoundaryTessellationReport {
    /** Side of the cubic cells of the sampling grid, in world units. */
    private double cellSize;
    /** Grid nodes along x, y and z. */
    private final long[] nodeCounts = new long[3];
    /**
    Grid lines whose ray classification failed; their nodes were
    classified one by one.
    */
    private long pointClassifiedLines;
    /** Nodes whose containment stayed unknown; they count as outside. */
    private long unknownNodes;
    /**
    Edge crossings found by a ray hit on the body; the others are the edge
    midpoints.
    */
    private long exactCrossings;
    private long midpointCrossings;
    /**
    Mesh vertices moved onto the body's boundary by a ray hit; the others
    stay at the mean of their cell's crossings.
    */
    private long boundaryVertices;
    private long cellVertices;
    /**
    Crossings on the region's sides, where the mesh closes a solid that
    continues beyond the region.
    */
    private long regionCrossings;
    private long triangles;

    public SolidBoundaryTessellationReport()
    {
        clear();
    }

    public void clear()
    {
        cellSize = 0;
        nodeCounts[0] = nodeCounts[1] = nodeCounts[2] = 0;
        pointClassifiedLines = 0;
        unknownNodes = 0;
        exactCrossings = 0;
        midpointCrossings = 0;
        boundaryVertices = 0;
        cellVertices = 0;
        regionCrossings = 0;
        triangles = 0;
    }

    public double getCellSize()
    {
        return cellSize;
    }

    public void setCellSize(double value)
    {
        cellSize = value;
    }

    /// BORROW (return): attribute `nodeCounts`.
    public long[] getNodeCounts()
    {
        return nodeCounts;
    }

    public long getPointClassifiedLines()
    {
        return pointClassifiedLines;
    }

    public void setPointClassifiedLines(long value)
    {
        pointClassifiedLines = value;
    }

    public long getUnknownNodes()
    {
        return unknownNodes;
    }

    public void setUnknownNodes(long value)
    {
        unknownNodes = value;
    }

    public long getExactCrossings()
    {
        return exactCrossings;
    }

    public void setExactCrossings(long value)
    {
        exactCrossings = value;
    }

    public long getMidpointCrossings()
    {
        return midpointCrossings;
    }

    public void setMidpointCrossings(long value)
    {
        midpointCrossings = value;
    }

    public long getBoundaryVertices()
    {
        return boundaryVertices;
    }

    public void setBoundaryVertices(long value)
    {
        boundaryVertices = value;
    }

    public long getCellVertices()
    {
        return cellVertices;
    }

    public void setCellVertices(long value)
    {
        cellVertices = value;
    }

    public long getRegionCrossings()
    {
        return regionCrossings;
    }

    public void setRegionCrossings(long value)
    {
        regionCrossings = value;
    }

    public long getTriangles()
    {
        return triangles;
    }

    public void setTriangles(long value)
    {
        triangles = value;
    }
}
