// Resolution and accuracy of a SolidBoundaryTessellator mesh.
export class SolidBoundaryTessellationReport {
    // Side of the cubic cells of the sampling grid, in world units.
    private cellSize = 0;
    // Grid nodes along x, y and z.
    private readonly nodeCounts: number[] = [0, 0, 0];
    // Grid lines whose ray classification failed; their nodes were
    // classified one by one.
    private pointClassifiedLines = 0;
    // Nodes whose containment stayed unknown; they count as outside.
    private unknownNodes = 0;
    // Edge crossings found by a ray hit on the body; the others are the edge
    // midpoints.
    private exactCrossings = 0;
    private midpointCrossings = 0;
    // Mesh vertices moved onto the body's boundary by a ray hit; the others
    // stay at the mean of their cell's crossings.
    private boundaryVertices = 0;
    private cellVertices = 0;
    // Crossings on the region's sides, where the mesh closes a solid that
    // continues beyond the region.
    private regionCrossings = 0;
    private triangles = 0;

    public constructor() {
        this.clear();
    }

    public clear(): void {
        this.cellSize = 0;
        this.nodeCounts[0] = this.nodeCounts[1] = this.nodeCounts[2] = 0;
        this.pointClassifiedLines = 0;
        this.unknownNodes = 0;
        this.exactCrossings = 0;
        this.midpointCrossings = 0;
        this.boundaryVertices = 0;
        this.cellVertices = 0;
        this.regionCrossings = 0;
        this.triangles = 0;
    }

    public getCellSize(): number {
        return this.cellSize;
    }

    public setCellSize(value: number): void {
        this.cellSize = value;
    }

    /// BORROW (return): attribute `nodeCounts`
    public getNodeCounts(): number[] {
        return this.nodeCounts;
    }

    public getPointClassifiedLines(): number {
        return this.pointClassifiedLines;
    }

    public setPointClassifiedLines(value: number): void {
        this.pointClassifiedLines = value;
    }

    public getUnknownNodes(): number {
        return this.unknownNodes;
    }

    public setUnknownNodes(value: number): void {
        this.unknownNodes = value;
    }

    public getExactCrossings(): number {
        return this.exactCrossings;
    }

    public setExactCrossings(value: number): void {
        this.exactCrossings = value;
    }

    public getMidpointCrossings(): number {
        return this.midpointCrossings;
    }

    public setMidpointCrossings(value: number): void {
        this.midpointCrossings = value;
    }

    public getBoundaryVertices(): number {
        return this.boundaryVertices;
    }

    public setBoundaryVertices(value: number): void {
        this.boundaryVertices = value;
    }

    public getCellVertices(): number {
        return this.cellVertices;
    }

    public setCellVertices(value: number): void {
        this.cellVertices = value;
    }

    public getRegionCrossings(): number {
        return this.regionCrossings;
    }

    public setRegionCrossings(value: number): void {
        this.regionCrossings = value;
    }

    public getTriangles(): number {
        return this.triangles;
    }

    public setTriangles(value: number): void {
        this.triangles = value;
    }
}
