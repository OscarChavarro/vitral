/**
Port of `vsdk.toolkit.render.stereo.AutoStereogramParameters`.

Parameters of the single image random dot stereograms (SIRD) built by
`AutoStereogramGenerator` for the autostereogram stereo strategy. Distances
are in inches, resolutions in points per inch.

Java's two constructors are one here, with every parameter defaulted.
*/
export class AutoStereogramParameters {
    public static readonly DEFAULT_OBSERVATION_DISTANCE: number = 14.0;
    public static readonly DEFAULT_EYE_SEPARATION_DISTANCE: number = 2.3228;
    public static readonly DEFAULT_MAX_DISTANCE: number = 12;
    public static readonly DEFAULT_MIN_DISTANCE: number = 6;
    public static readonly DEFAULT_HORIZONTAL_PPI: number = 112;
    public static readonly DEFAULT_VERTICAL_PPI: number = 112;
    /// Side of the test pattern used when there is no tile pattern
    public static readonly DEFAULT_TILE_PATTERN_SIZE: number = 64;

    private observationDistance: number;
    private eyeSeparationDistance: number;
    private maxDistance: number;
    private minDistance: number;
    private horizontalPPI: number;
    private verticalPPI: number;

    public constructor(
        observationDistance: number = AutoStereogramParameters.DEFAULT_OBSERVATION_DISTANCE,
        eyeSeparationDistance: number = AutoStereogramParameters.DEFAULT_EYE_SEPARATION_DISTANCE,
        maxDistance: number = AutoStereogramParameters.DEFAULT_MAX_DISTANCE,
        minDistance: number = AutoStereogramParameters.DEFAULT_MIN_DISTANCE,
        horizontalPPI: number = AutoStereogramParameters.DEFAULT_HORIZONTAL_PPI,
        verticalPPI: number = AutoStereogramParameters.DEFAULT_VERTICAL_PPI,
    ) {
        this.observationDistance = observationDistance;
        this.eyeSeparationDistance = eyeSeparationDistance;
        this.maxDistance = maxDistance;
        this.minDistance = minDistance;
        this.horizontalPPI = horizontalPPI;
        this.verticalPPI = verticalPPI;
    }

    public getObservationDistance(): number {
        return this.observationDistance;
    }

    public setObservationDistance(observationDistance: number): void {
        this.observationDistance = observationDistance;
    }

    public getEyeSeparationDistance(): number {
        return this.eyeSeparationDistance;
    }

    public setEyeSeparationDistance(eyeSeparationDistance: number): void {
        this.eyeSeparationDistance = eyeSeparationDistance;
    }

    public getMaxDistance(): number {
        return this.maxDistance;
    }

    public setMaxDistance(maxDistance: number): void {
        this.maxDistance = maxDistance;
    }

    public getMinDistance(): number {
        return this.minDistance;
    }

    public setMinDistance(minDistance: number): void {
        this.minDistance = minDistance;
    }

    public getHorizontalPPI(): number {
        return this.horizontalPPI;
    }

    public setHorizontalPPI(horizontalPPI: number): void {
        this.horizontalPPI = horizontalPPI;
    }

    public getVerticalPPI(): number {
        return this.verticalPPI;
    }

    public setVerticalPPI(verticalPPI: number): void {
        this.verticalPPI = verticalPPI;
    }
}
