package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;


/**
Count of the scratch buffer samples a top-level element covers.
Java adaptation: the C++ port's ElementSamples is an immutable value, replaced
in its list for every run of samples added to it. Here the counting that
creates an instance (ScratchVisibilityWorkspace.addSamples) adds to it in
place, so that counting allocates one object per visible element and not one
per run; once that counting ends (the next one starts with a new list of new
instances) it does not change any more, and it can be shared, as the sample
pools of the parallel Jacobi workers do.
*/
public final class ElementSamples {
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver.
    private final GalerkinElement elementRef;
    private int samples;

    public ElementSamples() {
        this(null, 0);
    }

    /// ARENA: `inElementRef`: element of the `GalerkinElementTable` of the state; released with its
    /// tree by the solver.
    public ElementSamples(GalerkinElement inElementRef, int inSamples) {
        elementRef = inElementRef;
        samples = inSamples;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    public GalerkinElement getElement() {
        return elementRef;
    }

    public int getSamples() {
        return samples;
    }

    /** For ScratchVisibilityWorkspace only, during the counting that created this instance */
    void addSamples(int inSamples) {
        samples += inSamples;
    }
}
