/**
The direct potential (importance received straight from the eye) of every
face of the GalerkinFaceTable, by face index, with the maximum direct
potential and the maximum direct importance (potential times area) of a face,
the reference values of the potential errors. An input of importance-driven
solves: the host computes the potentials from its camera and copies them here
before each iteration.

Data: written by the host between iterations, read by the solver.
*/
export class GalerkinDirectPotentials {
    /// OWN: part of this object until `GalerkinDirectPotentials.setNumberOfFaces`
    private potentials: Float64Array; // numberOfFaces entries
    private numberOfFaces: number;
    private maximumPotential: number;
    private maximumImportance: number;

    /** No faces, maximums zero */
    public constructor() {
        this.potentials = new Float64Array(0);
        this.numberOfFaces = 0;
        this.maximumPotential = 0.0;
        this.maximumImportance = 0.0;
    }

    /** Makes room for inNumberOfFaces faces; a new size sets every potential to zero */
    public setNumberOfFaces(inNumberOfFaces: number): void {
        if (inNumberOfFaces === this.numberOfFaces) {
            return;
        }
        this.numberOfFaces = inNumberOfFaces > 0 ? inNumberOfFaces : 0;
        this.potentials = new Float64Array(this.numberOfFaces);
    }

    public getNumberOfFaces(): number {
        return this.numberOfFaces;
    }

    public get(faceIndex: number): number {
        return this.potentials[faceIndex]!;
    }

    public set(faceIndex: number, potential: number): void {
        this.potentials[faceIndex] = potential;
    }

    public getMaximumPotential(): number {
        return this.maximumPotential;
    }

    public getMaximumImportance(): number {
        return this.maximumImportance;
    }

    public setMaximums(inMaximumPotential: number, inMaximumImportance: number): void {
        this.maximumPotential = inMaximumPotential;
        this.maximumImportance = inMaximumImportance;
    }
}
