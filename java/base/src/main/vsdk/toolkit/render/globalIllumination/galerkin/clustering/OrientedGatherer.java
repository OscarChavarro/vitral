package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;

public final class OrientedGatherer implements ClusterLeafOperation {
    /// ARENA: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    private Interaction linkRef;
    /// BORROW: array of the caller; valid during the cluster traversal.
    private ColorRgbCell[] sourceRadianceRef;

    /// ARENA: `inLinkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    /// BORROW: `inSourceRadianceRef`: kept in attribute `sourceRadianceRef` (see its owner).
    public OrientedGatherer(Interaction inLinkRef, ColorRgbCell[] inSourceRadianceRef) {
        linkRef = inLinkRef;
        sourceRadianceRef = inSourceRadianceRef;
    }

    /**
Element is a surface element belonging to the receiver cluster
in the interaction. This routines gathers radiance to this receiver
surface, taking into account the projected area of the receiver
towards the midpoint of the source, ignoring visibility in the receiver
cluster
*/
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call.
    @Override
    public void apply(
        GalerkinElement galerkinElementRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        double areaFactor = ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(galerkinElementRef, epsilon) /
                            (0.25 * linkRef.getReceiverElement().getArea());

        ClusterTraversalStrategy.isotropicGatherRadiance(galerkinElementRef, areaFactor, linkRef, sourceRadianceRef);
    }
}
