#ifndef __SOLID_BOUNDARY_TESSELLATION_REPORT__
#define __SOLID_BOUNDARY_TESSELLATION_REPORT__

// Resolution and accuracy of a SolidBoundaryTessellator mesh.
class SolidBoundaryTessellationReport {
private:
    // Side of the cubic cells of the sampling grid, in world units.
    double cellSize;
    // Grid nodes along x, y and z.
    long int nodeCounts[3];
    // Grid lines whose ray classification failed; their nodes were
    // classified one by one.
    long int pointClassifiedLines;
    // Nodes whose containment stayed unknown; they count as outside.
    long int unknownNodes;
    // Edge crossings found by a ray hit on the body; the others are the edge
    // midpoints.
    long int exactCrossings;
    long int midpointCrossings;
    // Mesh vertices moved onto the body's boundary by a ray hit; the others
    // stay at the mean of their cell's crossings.
    long int boundaryVertices;
    long int cellVertices;
    // Crossings on the region's sides, where the mesh closes a solid that
    // continues beyond the region.
    long int regionCrossings;
    long int triangles;

public:

    SolidBoundaryTessellationReport();
    void clear();

    double getCellSize() const { return cellSize; }
    void setCellSize(double value) { cellSize = value; }
    /// BORROW (return): array `nodeCounts`; never deleted by the caller.
    const long *getNodeCounts() const { return nodeCounts; }
    /// BORROW (return): array `nodeCounts`; never deleted by the caller.
    long *getNodeCounts() { return nodeCounts; }
    long getPointClassifiedLines() const { return pointClassifiedLines; }
    void setPointClassifiedLines(long value) { pointClassifiedLines = value; }
    long getUnknownNodes() const { return unknownNodes; }
    void setUnknownNodes(long value) { unknownNodes = value; }
    long getExactCrossings() const { return exactCrossings; }
    void setExactCrossings(long value) { exactCrossings = value; }
    long getMidpointCrossings() const { return midpointCrossings; }
    void setMidpointCrossings(long value) { midpointCrossings = value; }
    long getBoundaryVertices() const { return boundaryVertices; }
    void setBoundaryVertices(long value) { boundaryVertices = value; }
    long getCellVertices() const { return cellVertices; }
    void setCellVertices(long value) { cellVertices = value; }
    long getRegionCrossings() const { return regionCrossings; }
    void setRegionCrossings(long value) { regionCrossings = value; }
    long getTriangles() const { return triangles; }
    void setTriangles(long value) { triangles = value; }
};

#endif
