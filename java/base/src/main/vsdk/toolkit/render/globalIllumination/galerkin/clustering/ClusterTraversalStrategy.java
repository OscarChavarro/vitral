/**
Cluster-specific operations

Reference:

[SILL1995a] Sillion & Drettakis, "Featured-based Control of Visibility Error: A Multi-resolution
Clustering Algorithm for Global Illumination", SIGGRAPH '95 p145
*/

package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.ElementSamples;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.ScratchVisibilityWorkspace;

/**
The scratch workspace, used by the Z-visibility clustering strategy only (it
may be null for the others), is the one of the calling thread
*/
public class ClusterTraversalStrategy {
    /**
Executes func for every surface element in the cluster
*/
    /// BORROW: `leafOperationRef`, `parentElementRef`, `galerkinStateRef`: valid during the call.
    public static void traverseAllLeafElements(
        ClusterLeafOperation leafOperationRef,
        GalerkinElement parentElementRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        if ( !parentElementRef.isCluster() && leafOperationRef != null ) {
            leafOperationRef.apply(parentElementRef, galerkinStateRef, epsilon);
        }
        else {
            for ( int i = 0;
                parentElementRef.getIrregularSubElements() != null && i < parentElementRef.getIrregularSubElements().size();
                i++ ) {
                /// BORROW: element of a list; valid in this method.
                GalerkinElement childClusterRef = parentElementRef.getIrregularSubElements().get(i);
                traverseAllLeafElements(leafOperationRef, childClusterRef, galerkinStateRef, epsilon);
            }
        }
    }

    /**
Returns the radiance or un-shot radiance (depending on the
iteration method) emitted by the source element, a cluster,
towards the samplePoint point
*/
    /// ARENA: `sourceElementRef`: element of the `GalerkinElementTable` of the state; released with
    /// its tree by the solver.
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call.
    public static ColorRgb clusterRadianceToSamplePoint(
        GalerkinElement sourceElementRef,
        Vector3Dd samplePoint,
        ScratchVisibilityWorkspace scratchRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        switch ( galerkinStateRef.getClusteringStrategy() ) {
            case ISOTROPIC:
                // A copy of the cells, as the C++ return by value
                return sourceElementRef.getRadiance()[0].toColorRgb();
            case ORIENTED: {
                // Accumulate the power emitted by the patches in the source cluster
                // towards the samplePoint point
                PowerAccumulator leafOperation = new PowerAccumulator(new ColorRgb(0.0, 0.0, 0.0), samplePoint);
                traverseAllLeafElements(leafOperation, sourceElementRef, galerkinStateRef, epsilon);
                final ColorRgb sourceRadiance = leafOperation.getAccumulatedRadiance();

                // Divide by the source area used for computing the form factor:
                // sourceElement.area / 4.0 (average projected area)
                return sourceRadiance.multiply(4.0 / sourceElementRef.getArea());
            }
            case Z_VISIBILITY:
                if ( !sourceElementRef.isCluster() || sourceElementRef.getClusterBounds().containsPointWithTolerance(samplePoint, 0.0) ) {
                    return sourceElementRef.getRadiance()[0].toColorRgb();
                } else {
                    double areaFactor;

                    // Render pointers to the elements in the source cluster into the scratch frame
                    // buffer, seen from the samplePoint point
                    final AxisAlignedBoundingBox boundingBox =
                        ScratchVisibilityStrategy.scratchRenderElements(sourceElementRef, samplePoint, scratchRef, galerkinStateRef, epsilon);

                    // Compute average radiance on the virtual screen
                    ColorRgb sourceRadiance = ScratchVisibilityStrategy.scratchRadiance(scratchRef, galerkinStateRef);

                    // Area factor = area of virtual screen / source cluster area used for
                    // form factor computation
                    areaFactor = (boundingBox.extent(0) * boundingBox.extent(1)) / (0.25 * sourceElementRef.getArea());
                    sourceRadiance = sourceRadiance.multiply((double)areaFactor);
                    return sourceRadiance;
                }
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "clusterRadianceToSamplePoint", String.format("Invalid clustering strategy %s\n", galerkinStateRef.getClusteringStrategy()));
                return new ColorRgb(0.0, 0.0, 0.0); // Not reached: a FATAL_ERROR report throws
        }
    }

    /**
Determines the average radiance or un-shot radiance (depending on
the iteration method) emitted by the source cluster towards the
receiver in the link. The source should be a cluster
*/
    /// BORROW: `linkRef`, `scratchRef`, `galerkinStateRef`: valid during the call.
    public static ColorRgb sourceClusterRadiance(Interaction linkRef, ScratchVisibilityWorkspace scratchRef, GalerkinState galerkinStateRef, double epsilon) {
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = linkRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = linkRef.getReceiverElement();
        if ( !sourceElementRef.isCluster() || sourceElementRef == receiverElementRef ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "sourceClusterRadiance", "Source and receiver are the same or receiver is not a cluster");
        }
        return clusterRadianceToSamplePoint(sourceElementRef, receiverElementRef.midPoint(), scratchRef, galerkinStateRef, epsilon);
    }

    /**
Computes projected area of receiver surface element towards the sample point.
Ignores intra cluster visibility
*/
    /// BORROW: `receiverElementRef`: valid during the call.
    public static double surfaceProjectedAreaToSamplePoint(GalerkinElement receiverElementRef, double epsilon) {
        double rcvCos;
        Vector3Dd dir = new Vector3Dd();
        Vector3Dd samplePoint = new Vector3Dd();

        dir = samplePoint.subtract(receiverElementRef.getFace().getMidPoint());
        double distance = dir.length();
        if ( distance < epsilon ) {
            rcvCos = 1.0;
        }
        else {
            rcvCos = dir.dotProduct(receiverElementRef.getFace().getNormal()) / distance;
        }
        if ( rcvCos <= 0.0 ) {
            // Sample point is behind the receiverElement
            return 0.0;
        }

        return rcvCos * receiverElementRef.getArea();
    }

    /**
Computes projected area of receiver cluster as seen from the midpoint of the source,
ignoring intra-receiver visibility
*/
    /// BORROW: `linkRef`, `scratchRef`, `galerkinStateRef`: valid during the call.
    public static double receiverArea(Interaction linkRef, ScratchVisibilityWorkspace scratchRef, GalerkinState galerkinStateRef, double epsilon) {
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = linkRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = linkRef.getReceiverElement();
        if ( !receiverElementRef.isCluster() || sourceElementRef == receiverElementRef ) {
            return receiverElementRef.getArea();
        }

        switch ( galerkinStateRef.getClusteringStrategy() ) {
            case ISOTROPIC:
                return receiverElementRef.getArea();
            case ORIENTED: {
                ProjectedAreaAccumulator leafOperation = new ProjectedAreaAccumulator();
                traverseAllLeafElements(leafOperation, receiverElementRef, galerkinStateRef, epsilon);
                return leafOperation.getTotalProjectedArea();
            }
            case Z_VISIBILITY: {
                Vector3Dd samplePoint = sourceElementRef.midPoint();
                if ( receiverElementRef.getClusterBounds().containsPointWithTolerance(samplePoint, 0.0) ) {
                    return receiverElementRef.getArea();
                } else {
                    final AxisAlignedBoundingBox boundingBox =
                        ScratchVisibilityStrategy.scratchRenderElements(receiverElementRef, samplePoint, scratchRef, galerkinStateRef, epsilon);

                    // Projected area is the number of non-background pixels over
                    // the total number of pixels * area of the virtual screen
                    double projectedArea =
                        (double)ScratchVisibilityStrategy.scratchNonBackgroundPixels(scratchRef) *
                        boundingBox.extent(0) * boundingBox.extent(1) /
                        (double)(scratchRef.getBuffer().getViewportWidth() * scratchRef.getBuffer().getViewportHeight());
                    return projectedArea;
                }
            }
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "receiverArea", String.format("Invalid clustering strategy %s", galerkinStateRef.getClusteringStrategy()));
                return 0.0; // Not reached: a FATAL_ERROR report throws
        }
    }

    /**
Gathers radiance over the interaction, from the interaction source to
the specified receiver element. areaFactor is a correction factor
to account for the fact that the receiver cluster area/4 was used in
form factor computations instead of the true receiver area. The source
radiance is explicit given
*/
    /// BORROW: `rcvRef`, `linkRef`, `sourceRadianceRef`: valid during the call.
    public static void isotropicGatherRadiance(
        GalerkinElement rcvRef,
        double areaFactor,
        Interaction linkRef,
        ColorRgbCell[] sourceRadianceRef)
    {
        /// BORROW: result of `GalerkinElement.getReceivedRadiance`; valid in this method.
        ColorRgbCell[] rcvRadRef = rcvRef.getReceivedRadiance();

        if ( linkRef.getNumberOfBasisFunctionsOnReceiver() == 1 && linkRef.getNumberOfBasisFunctionsOnSource() == 1 ) {
            rcvRadRef[0].set(rcvRadRef[0].addScaled((double)(areaFactor * linkRef.getK(0)), sourceRadianceRef[0]));
        }
        else {
            int a = Math.min(linkRef.getNumberOfBasisFunctionsOnReceiver(), rcvRef.getBasisSize());
            int b = Math.min(linkRef.getNumberOfBasisFunctionsOnSource(), linkRef.getSourceElement().getBasisSize());
            for ( int alpha = 0; alpha < a; alpha++ ) {
                for ( int beta = 0; beta < b; beta++ ) {
                    rcvRadRef[alpha].set(rcvRadRef[alpha].addScaled((double)(areaFactor * linkRef.getK(alpha * linkRef.getNumberOfBasisFunctionsOnSource() + beta)), sourceRadianceRef[beta]));
                }
            }
        }
    }

    /**
Distributes the source radiance to the surface elements in the
receiver cluster
*/
    /// ARENA: `linkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    /// BORROW: `srcRadRef`: kept in attribute `sourceRadianceRef` (see its owner).
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call.
    public static void gatherRadiance(Interaction linkRef, ColorRgbCell[] srcRadRef, ScratchVisibilityWorkspace scratchRef, GalerkinState galerkinStateRef, double epsilon) {
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = linkRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = linkRef.getReceiverElement();
        if ( !receiverElementRef.isCluster() || sourceElementRef == receiverElementRef ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "gatherRadiance", "Source and receiver are the same or receiver is not a cluster");
        }

        switch ( galerkinStateRef.getClusteringStrategy() ) {
            case ISOTROPIC:
                isotropicGatherRadiance(receiverElementRef, 1.0, linkRef, srcRadRef);
                break;
            case ORIENTED: {
                OrientedGatherer leafOperation = new OrientedGatherer(linkRef, srcRadRef);
                traverseAllLeafElements(leafOperation, receiverElementRef, galerkinStateRef, epsilon);
                break;
            }
            case Z_VISIBILITY: {
                double[] pixelArea = new double[1];
                if ( receiverSamples(linkRef, scratchRef, galerkinStateRef, pixelArea, epsilon) ) {
                    final ArrayList<ElementSamples> visible = scratchRef.getVisibleElements();
                    gatherRadianceFromSamples(linkRef, srcRadRef, pixelArea[0], visible, 0, visible.size());
                } else {
                    OrientedGatherer leafOperation = new OrientedGatherer(linkRef, srcRadRef);
                    traverseAllLeafElements(leafOperation, receiverElementRef, galerkinStateRef, epsilon);
                }
                break;
            }
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "gatherRadiance", String.format("Invalid clustering strategy %s", galerkinStateRef.getClusteringStrategy()));
        }
    }

    /**
Z-visibility clustering: when the receiver cluster of the link is seen from
outside (the midpoint of the source lies outside its bounding box), renders
its elements seen from that point and counts, in the workspace, how many
samples each one covers. Returns false, rendering nothing, otherwise.
@param pixelAreaRef out: [0] is the area of the virtual screen a sample covers
*/
    /// BORROW: `linkRef`, `scratchRef`, `galerkinStateRef`, `pixelAreaRef`: valid during the call.
    public static boolean receiverSamples(
        Interaction linkRef,
        ScratchVisibilityWorkspace scratchRef,
        GalerkinState galerkinStateRef,
        double[] pixelAreaRef,
        double epsilon)
    {
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = linkRef.getReceiverElement();
        Vector3Dd samplePoint = linkRef.getSourceElement().midPoint();
        if ( receiverElementRef.getClusterBounds().containsPointWithTolerance(samplePoint, 0.0) ) {
            return false;
        }

        final AxisAlignedBoundingBox boundingBox =
            ScratchVisibilityStrategy.scratchRenderElements(receiverElementRef, samplePoint, scratchRef, galerkinStateRef, epsilon);

        // Count how many pixels each element occupies in the scratch frame buffer
        ScratchVisibilityStrategy.scratchPixelsPerElement(scratchRef, galerkinStateRef);

        // Area corresponding to one pixel in the scratch frame buffer (virtual screen)
        pixelAreaRef[0] = ScratchVisibilityStrategy.scratchPixelArea(boundingBox, scratchRef);
        return true;
    }

    /**
Gathers the radiance to each element of the receiver cluster that occupies at
least one sample of its rendering, as counted by receiverSamples. The visible
fraction of an element is estimated from its samples times pixelArea,
normalized by one quarter of the receiver area. Each element receives one
sum, so the order of the elements does not change the result: only the
visible ones are visited, not every leaf of the cluster.
Java adaptation: the C++ port takes a pointer to the first of the elements;
here it is the list holding them and the index of the first
*/
    /// BORROW: `linkRef`, `srcRadRef`, `visibleElementsRef`: valid during the call.
    public static void gatherRadianceFromSamples(
        Interaction linkRef,
        ColorRgbCell[] srcRadRef,
        double pixelArea,
        ArrayList<ElementSamples> visibleElementsRef,
        int firstVisibleElement,
        int numberOfVisibleElements)
    {
        for ( int i = 0; i < numberOfVisibleElements; i++ ) {
            final ElementSamples visible = visibleElementsRef.get(firstVisibleElement + i);
            double areaFactor = pixelArea * (double)visible.getSamples() / (0.25 * linkRef.getReceiverElement().getArea());
            isotropicGatherRadiance(visible.getElement(), areaFactor, linkRef, srcRadRef);
        }
    }

    /// BORROW: `clusterRef`, `galerkinStateRef`: valid during the call.
    public static ColorRgb maxRadiance(GalerkinElement clusterRef, GalerkinState galerkinStateRef, double epsilon) {
        MaximumRadianceAccumulator leafOperation = new MaximumRadianceAccumulator();
        traverseAllLeafElements(leafOperation, clusterRef, galerkinStateRef, epsilon);
        return leafOperation.getAccumulatedRadiance();
    }
}
