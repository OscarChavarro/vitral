package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

/**
The direct potential (importance received straight from the eye) of every
face of the GalerkinFaceTable, by face index, with the maximum direct
potential and the maximum direct importance (potential times area) of a face,
the reference values of the potential errors. An input of importance-driven
solves: the host computes the potentials from its camera and copies them here
before each iteration.

Data: written by the host between iterations, read by the solver.
*/
public final class GalerkinDirectPotentials {
    /// OWN: part of this object; released with it, or in
    /// `GalerkinDirectPotentials.setNumberOfFaces`.
    private double[] potentials; // numberOfFaces entries
    private int numberOfFaces;
    private double maximumPotential;
    private double maximumImportance;

    /** No faces, maximums zero */
    public GalerkinDirectPotentials() {
        potentials = null;
        numberOfFaces = 0;
        maximumPotential = 0.0;
        maximumImportance = 0.0;
    }

    /** Makes room for inNumberOfFaces faces; a new size sets every potential to zero */
    public void setNumberOfFaces(int inNumberOfFaces) {
        if ( inNumberOfFaces == numberOfFaces ) {
            return;
        }
        numberOfFaces = inNumberOfFaces > 0 ? inNumberOfFaces : 0;
        potentials = numberOfFaces > 0 ? new double[numberOfFaces] : null;
    }

    public int getNumberOfFaces() {
        return numberOfFaces;
    }

    public double get(int faceIndex) {
        return potentials[faceIndex];
    }

    public void set(int faceIndex, double potential) {
        potentials[faceIndex] = potential;
    }

    public double getMaximumPotential() {
        return maximumPotential;
    }

    public double getMaximumImportance() {
        return maximumImportance;
    }

    public void setMaximums(double inMaximumPotential, double inMaximumImportance) {
        maximumPotential = inMaximumPotential;
        maximumImportance = inMaximumImportance;
    }
}
