package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking;

import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;

/**
A link of the global pass: the receiver element gathers radiance from the
source element through the form factor
F = 1 / A_r integral over the receiver of the point-to-source form factor
(visibility included), the coefficient of the constant basis. The minimum
and maximum of the point-to-source form factor over the cubature nodes of the
receiver estimate its variation for refinement; sampling does not provide a
guaranteed mathematical bound on the variation over the whole receiver
([LISC1993] equation 2). Its visibility class says whether the form
factor was computed with shadow rays (PARTIAL) or without (VISIBLE). Stored with the receiver, which owns it. Immutable.
*/
public final class TriangleLink {
    private final TriangleElement receiver;
    private final TriangleElement source;
    private final double formFactor;
    private final double minimumPointFormFactor;
    private final double maximumPointFormFactor;
    private final double unoccludedFormFactor;
    private final ShadowRegions.Visibility visibility;

    public TriangleLink(
        TriangleElement inReceiver,
        TriangleElement inSource,
        double inFormFactor,
        double inMinimumPointFormFactor,
        double inMaximumPointFormFactor,
        double inUnoccludedFormFactor,
        ShadowRegions.Visibility inVisibility) {
        receiver = inReceiver;
        source = inSource;
        formFactor = inFormFactor;
        minimumPointFormFactor = inMinimumPointFormFactor;
        maximumPointFormFactor = inMaximumPointFormFactor;
        unoccludedFormFactor = inUnoccludedFormFactor;
        visibility = inVisibility;
    }

    public TriangleElement getReceiver() {
        return receiver;
    }

    public TriangleElement getSource() {
        return source;
    }

    public double getFormFactor() {
        return formFactor;
    }

    public double getMinimumPointFormFactor() {
        return minimumPointFormFactor;
    }

    public double getMaximumPointFormFactor() {
        return maximumPointFormFactor;
    }

    public ShadowRegions.Visibility getVisibility() {
        return visibility;
    }

    /** The form factor without the shadow rays (equal to the form factor for a VISIBLE link) */
    public double getUnoccludedFormFactor() {
        return unoccludedFormFactor;
    }

    /** The visible fraction of the link: form factor over unoccluded form factor */
    public double getVisibleFraction() {
        if ( unoccludedFormFactor <= 0.0 ) {
            return 0.0;
        }
        final double fraction = formFactor / unoccludedFormFactor;
        return fraction > 1.0 ? 1.0 : fraction;
    }
}
