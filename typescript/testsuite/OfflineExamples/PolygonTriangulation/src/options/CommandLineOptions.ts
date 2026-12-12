// VSDK classes
import type { Polygon2D, TriangulationConstraints } from "@vitral/base";

// Application classes
import { PolygonModel } from "../model/PolygonModel.js";

/**
Immutable options chosen by the user. `PolygonTriangulationOptions` creates them.
*/
export class CommandLineOptions {
    private readonly inputFileName: string;
    private readonly outputFileName: string;
    private readonly outputDirectory: string;
    private readonly zoneWidth: number;
    private readonly zoneHeight: number;
    private readonly algorithmName: string;
    private readonly edgeLength: number;
    private readonly triangleCount: number;

    public constructor(
        inputFileName: string,
        outputFileName: string,
        outputDirectory: string,
        zoneWidth: number,
        zoneHeight: number,
        algorithmName: string,
        edgeLength: number,
        triangleCount: number,
    ) {
        this.inputFileName = inputFileName;
        this.outputFileName = outputFileName;
        this.outputDirectory = outputDirectory;
        this.zoneWidth = zoneWidth;
        this.zoneHeight = zoneHeight;
        this.algorithmName = algorithmName;
        this.edgeLength = edgeLength;
        this.triangleCount = triangleCount;
    }

    public toPolygonModel(polygon2D: Polygon2D, constraints: TriangulationConstraints): PolygonModel {
        return new PolygonModel(
            polygon2D,
            constraints,
            this.inputFileName,
            this.outputFileName,
            this.zoneWidth,
            this.zoneHeight,
        );
    }

    public getInputFileName(): string {
        return this.inputFileName;
    }

    /** It already includes the output directory. */
    public getOutputFileName(): string {
        return this.outputFileName;
    }

    /** Empty if the directory of the output file must already exist. */
    public getOutputDirectory(): string {
        return this.outputDirectory;
    }

    public getZoneWidth(): number {
        return this.zoneWidth;
    }

    public getZoneHeight(): number {
        return this.zoneHeight;
    }

    /** One of the names of `TriangulatorFactory`. */
    public getAlgorithmName(): string {
        return this.algorithmName;
    }

    /** Zero to use the triangle count. */
    public getEdgeLength(): number {
        return this.edgeLength;
    }

    public getTriangleCount(): number {
        return this.triangleCount;
    }
}
