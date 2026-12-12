// VSDK classes
import type { Polygon2D, TriangulationConstraints } from "@vitral/base";

/**
Immutable description of the work to do: the polygon to triangulate, its
constraints, and the image with two zones of the same size where it is drawn.
*/
export class PolygonModel {
    private readonly polygon2D: Polygon2D;
    private readonly constraints: TriangulationConstraints;
    private readonly inputFileName: string;
    private readonly outputFileName: string;
    private readonly zoneWidth: number;
    private readonly zoneHeight: number;

    public constructor(
        polygon2D: Polygon2D,
        constraints: TriangulationConstraints,
        inputFileName: string,
        outputFileName: string,
        zoneWidth: number,
        zoneHeight: number,
    ) {
        this.polygon2D = polygon2D;
        this.constraints = constraints;
        this.inputFileName = inputFileName;
        this.outputFileName = outputFileName;
        this.zoneWidth = zoneWidth;
        this.zoneHeight = zoneHeight;
    }

    public getPolygon2D(): Polygon2D {
        return this.polygon2D;
    }

    public getConstraints(): TriangulationConstraints {
        return this.constraints;
    }

    public getInputFileName(): string {
        return this.inputFileName;
    }

    public getOutputFileName(): string {
        return this.outputFileName;
    }

    public getZoneWidth(): number {
        return this.zoneWidth;
    }

    public getZoneHeight(): number {
        return this.zoneHeight;
    }

    public getImageWidth(): number {
        return this.zoneWidth * 2;
    }

    public getImageHeight(): number {
        return this.zoneHeight;
    }
}
