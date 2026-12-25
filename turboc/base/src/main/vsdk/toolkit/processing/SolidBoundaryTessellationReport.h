#ifndef __SLD_BNDRY_TSSLLTN_RPRT__
#define __SLD_BNDRY_TSSLLTN_RPRT__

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
    const long int *getNodeCounts() const { return nodeCounts; }
    /// BORROW (return): array `nodeCounts`; never deleted by the caller.
    long int *getNodeCounts() { return nodeCounts; }
    long int getPointClassifiedLines() const { return pointClassifiedLines; }
    void setPointClassifiedLines(long int value) { pointClassifiedLines = value; }
    long int getUnknownNodes() const { return unknownNodes; }
    void setUnknownNodes(long int value) { unknownNodes = value; }
    long int getExactCrossings() const { return exactCrossings; }
    void setExactCrossings(long int value) { exactCrossings = value; }
    long int getMidpointCrossings() const { return midpointCrossings; }
    void setMidpointCrossings(long int value) { midpointCrossings = value; }
    long int getBoundaryVertices() const { return boundaryVertices; }
    void setBoundaryVertices(long int value) { boundaryVertices = value; }
    long int getCellVertices() const { return cellVertices; }
    void setCellVertices(long int value) { cellVertices = value; }
    long int getRegionCrossings() const { return regionCrossings; }
    void setRegionCrossings(long int value) { regionCrossings = value; }
    long int getTriangles() const { return triangles; }
    void setTriangles(long int value) { triangles = value; }
};

#endif
