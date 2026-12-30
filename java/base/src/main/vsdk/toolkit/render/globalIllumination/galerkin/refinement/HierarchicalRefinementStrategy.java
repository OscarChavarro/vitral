package vsdk.toolkit.render.globalIllumination.galerkin.refinement;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;
import java.util.concurrent.locks.ReentrantLock;
import java.util.function.IntConsumer;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinClusteringStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinShaftCullMode;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.Shaft;
import vsdk.toolkit.render.globalIllumination.galerkin.clustering.ClusterTransportPlan;
import vsdk.toolkit.render.globalIllumination.galerkin.clustering.ClusterTraversalStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.formFactors.FormFactorStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.ElementSamples;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.FormFactorWorkspace;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.ScratchVisibilityWorkspace;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElementFlags;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRadiometry;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinCandidateList;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.ShaftPolygon;

/**
Shaft culling stuff for hierarchical refinement
*/
public class HierarchicalRefinementStrategy {
    /// BORROW: `galerkinStateRef`: valid during the call.
    private static void prepareRefinementIterationState(GalerkinState galerkinStateRef) {
        GalerkinRadiometry radiometry = galerkinStateRef.getRadiometry();
        galerkinStateRef.setRefinementMinimumArea(
            radiometry.getTotalArea() * galerkinStateRef.getRelMinElemArea());
        galerkinStateRef.setRefinementRadianceErrorThreshold(
            hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedRadiance())
            * galerkinStateRef.getRelLinkErrorThreshold());
        galerkinStateRef.setRefinementPowerErrorThresholdNumerator(
            hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedPower())
            * galerkinStateRef.getRelLinkErrorThreshold());
        galerkinStateRef.setRefinementMaxDirectPotential(
            galerkinStateRef.getDirectPotentials().getMaximumPotential());
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`: valid during the call.
    private static void hierarchicRefinementCull(
        GalerkinCandidateList[] candidatesListRef,
        Interaction interactionRef,
        boolean isClusteredGeometry,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        if ( candidatesListRef[0] == null ) {
            return;
        }

        if ( galerkinStateRef.getShaftCullMode() == vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinShaftCullMode.DO_SHAFT_CULLING_FOR_REFINEMENT
            || galerkinStateRef.getShaftCullMode() == vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING ) {
            Shaft shaft = new Shaft(galerkinStateRef.getFaces(), galerkinStateRef.getGeometries());
            ShaftPolygon rcvPolygon = new ShaftPolygon();
            ShaftPolygon srcPolygon = new ShaftPolygon();
            AxisAlignedBoundingBox srcBounds = AxisAlignedBoundingBox.empty();
            AxisAlignedBoundingBox rcvBounds = AxisAlignedBoundingBox.empty();

            if ( galerkinStateRef.getExactVisibility() != 0
                && !interactionRef.getReceiverElement().isCluster()
                && !interactionRef.getSourceElement().isCluster() ) {
                interactionRef.getReceiverElement().initPolygon(rcvPolygon);
                interactionRef.getSourceElement().initPolygon(srcPolygon);
                shaft.constructFromPolygonToPolygon(rcvPolygon, srcPolygon, epsilon);
            }
            else {
                shaft.constructFromBoundingBoxes( interactionRef.getReceiverElement().bounds(rcvBounds), interactionRef.getSourceElement().bounds(srcBounds), epsilon);
            }

            if ( interactionRef.getReceiverElement().isCluster() ) {
                shaft.setShaftDontOpen(interactionRef.getReceiverElement().getNode());
            }
            else {
                shaft.setShaftOmit(interactionRef.getReceiverElement().getFaceIndex());
            }

            if ( interactionRef.getSourceElement().isCluster() ) {
                shaft.setShaftDontOpen(interactionRef.getSourceElement().getNode());
            }
            else {
                shaft.setShaftOmit(interactionRef.getSourceElement().getFaceIndex());
            }

            /// OWN: new list given to the caller as its candidate list; released by
            /// `hierarchicRefinementUnCull`.
            GalerkinCandidateList culled = new GalerkinCandidateList();
            if ( isClusteredGeometry ) {
                shaft.cullNode(galerkinStateRef.getGeometries().getClusterRoot(), culled, galerkinStateRef.getShaftCullStrategy(), epsilon);
            }
            else {
                shaft.doCulling(candidatesListRef[0], culled, galerkinStateRef.getShaftCullStrategy(), epsilon);
            }
            candidatesListRef[0] = culled;
        }
    }

    /// BORROW: `candidatesListRef`, `galerkinStateRef`: valid during the call.
    private static void hierarchicRefinementUnCull(
        GalerkinCandidateList[] candidatesListRef,
        GalerkinState galerkinStateRef)
    {
        // Java: the culled list is garbage collected; the C++ port deletes it here
        // when shaft culling is on
    }

    private static double hierarchicRefinementColorToError(ColorRgb radiance) {
        return radiance.maximumComponent();
    }

    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call.
    private static double hierarchicRefinementLinkErrorThreshold(
        Interaction interactionRef,
        double receiverArea,
        GalerkinState galerkinStateRef)
    {
        double threshold = 0.0;
        switch ( galerkinStateRef.getErrorNorm() ) {
            case RADIANCE_ERROR:
                threshold = galerkinStateRef.getRefinementRadianceErrorThreshold();
                break;
            case POWER_ERROR:
                threshold = galerkinStateRef.getRefinementPowerErrorThresholdNumerator() / (Math.PI * receiverArea);
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "hierarchicRefinementEvaluateInteraction", "Invalid error norm");
        }

        if ( galerkinStateRef.getImportanceDriven() != 0
            && (galerkinStateRef.isJacobi()
                || galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL) ) {
            threshold /= 2.0 * interactionRef.getReceiverElement().getPotential() / galerkinStateRef.getRefinementMaxDirectPotential();
        }
        return threshold;
    }

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call.
    private static double hierarchicRefinementApproximationError(
        Interaction interactionRef,
        ColorRgb srcRho,
        ColorRgb rcvRho,
        ScratchVisibilityWorkspace scratchRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        ColorRgb error = new ColorRgb(0.0, 0.0, 0.0);
        ColorRgb srcRad = new ColorRgb(0.0, 0.0, 0.0);
        double approxError = 0.0;
        double approxError2;

        switch ( galerkinStateRef.getGalerkinIterationMethod() ) {
            case GAUSS_SEIDEL:
            case JACOBI:
            case PARALLEL_JACOBI:
                if ( interactionRef.getSourceElement().isCluster()
                    && interactionRef.getSourceElement() != interactionRef.getReceiverElement() ) {
                    srcRad = ClusterTraversalStrategy.maxRadiance(interactionRef.getSourceElement(), galerkinStateRef, epsilon);
                }
                else {
                    srcRad = interactionRef.getSourceElement().getRadiance()[0].toColorRgb();
                }
                error = rcvRho.multiply(interactionRef.getDeltaK()).multiply(srcRad);
                error = error.absolute();
                approxError = hierarchicRefinementColorToError(error);
                break;
            case SOUTH_WELL:
                if ( interactionRef.getSourceElement().isCluster()
                    && interactionRef.getSourceElement() != interactionRef.getReceiverElement() ) {
                    srcRad = ClusterTraversalStrategy.sourceClusterRadiance(interactionRef, scratchRef, galerkinStateRef, epsilon);
                }
                else {
                    srcRad = interactionRef.getSourceElement().getUnShotRadiance()[0].toColorRgb();
                }
                error = rcvRho.multiply(interactionRef.getDeltaK()).multiply(srcRad);
                error = error.absolute();
                approxError = hierarchicRefinementColorToError(error);

                if ( galerkinStateRef.getImportanceDriven() != 0 && interactionRef.getReceiverElement().isCluster() ) {
                    approxError2 = (hierarchicRefinementColorToError(srcRho)
                                    * interactionRef.getDeltaK() * interactionRef.getSourceElement().getUnShotPotential());
                    switch ( galerkinStateRef.getErrorNorm() ) {
                        case RADIANCE_ERROR:
                            approxError2 = approxError2 * (hierarchicRefinementColorToError(
                                galerkinStateRef.getRadiometry().getMaxSelfEmittedRadiance()) / galerkinStateRef.getDirectPotentials().getMaximumPotential());
                            break;
                        case POWER_ERROR:
                            approxError2 = approxError2 * (hierarchicRefinementColorToError(
                                galerkinStateRef.getRadiometry().getMaxSelfEmittedPower()) / Math.PI / galerkinStateRef.getDirectPotentials().getMaximumImportance());
                            break;
                        default:
                            break;
                    }
                    if ( approxError2 > approxError ) {
                        approxError = approxError2;
                    }
                }
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "hierarchicRefinementApproximationError", "Invalid iteration method");
        }
        return approxError;
    }

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call.
    private static double sourceClusterRadianceVariationError(
        Interaction interactionRef,
        ColorRgb rcvRho,
        double receiverArea,
        ScratchVisibilityWorkspace scratchRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        double K = interactionRef.getK(0);
        if ( K == 0.0 || rcvRho.isBlack() || interactionRef.getSourceElement().getRadiance()[0].isBlack() ) {
            return 0.0;
        }

        Vector3Dd[] rcVertices = new Vector3Dd[] {
            new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(),
            new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()
        };
        int numberOfReceiverVertices = interactionRef.getReceiverElement().vertices(rcVertices);

        ColorRgb minimumSourceRadiance = new ColorRgb();
        ColorRgb maximumSourceRadiance = new ColorRgb();
        ColorRgb error = new ColorRgb();
        minimumSourceRadiance = new ColorRgb(Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE);
        maximumSourceRadiance = new ColorRgb(-Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE);
        for ( int i = 0; i < numberOfReceiverVertices; i++ ) {
            ColorRgb radiance = ClusterTraversalStrategy.clusterRadianceToSamplePoint(
                interactionRef.getSourceElement(), rcVertices[i], scratchRef, galerkinStateRef, epsilon);
            minimumSourceRadiance = minimumSourceRadiance.minimum(radiance);
            maximumSourceRadiance = maximumSourceRadiance.maximum(radiance);
        }
        error = maximumSourceRadiance.subtract(minimumSourceRadiance);
        error = rcvRho.multiply((double)(K / receiverArea)).multiply(error);
        error = error.absolute();
        return hierarchicRefinementColorToError(error);
    }

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call.
    private static InteractionEvaluationCode hierarchicRefinementEvaluateInteraction(
        Interaction interactionRef,
        ScratchVisibilityWorkspace scratchRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        if ( !galerkinStateRef.isHierarchical() ) {
            return InteractionEvaluationCode.ACCURATE_ENOUGH;
        }

        double receiveArea;
        ColorRgb rcvRho = new ColorRgb();
        if ( interactionRef.getReceiverElement().isCluster() ) {
            rcvRho = new ColorRgb(1.0, 1.0, 1.0);
            receiveArea = ClusterTraversalStrategy.receiverArea(interactionRef, scratchRef, galerkinStateRef, epsilon);
        }
        else {
            rcvRho = interactionRef.getReceiverElement().getGalerkinState().topLevelElement(interactionRef.getReceiverElement().getFaceIndex()).getRd().toColorRgb();
            receiveArea = interactionRef.getReceiverElement().getArea();
        }

        ColorRgb srcRho = new ColorRgb();
        if ( interactionRef.getSourceElement().isCluster() ) {
            srcRho = new ColorRgb(1.0, 1.0, 1.0);
        }
        else {
            srcRho = interactionRef.getSourceElement().getGalerkinState().topLevelElement(interactionRef.getSourceElement().getFaceIndex()).getRd().toColorRgb();
        }

        double threshold = hierarchicRefinementLinkErrorThreshold(interactionRef, receiveArea, galerkinStateRef);
        double error = hierarchicRefinementApproximationError(interactionRef, srcRho, rcvRho, scratchRef, galerkinStateRef, epsilon);

        if ( interactionRef.getSourceElement().isCluster()
            && error < threshold
            && galerkinStateRef.getClusteringStrategy() != GalerkinClusteringStrategy.ISOTROPIC ) {
            error += sourceClusterRadianceVariationError(interactionRef, rcvRho, receiveArea, scratchRef, galerkinStateRef, epsilon);
        }

        double minimumArea = galerkinStateRef.getRefinementMinimumArea();

        InteractionEvaluationCode code = InteractionEvaluationCode.ACCURATE_ENOUGH;
        if ( error > threshold ) {
            if ( (!(interactionRef.getSourceElement().isCluster()
                    && (interactionRef.getSourceElement().getFlags() & GalerkinElementFlags.IS_LIGHT_SOURCE_MASK) != 0))
                && (receiveArea > interactionRef.getSourceElement().getArea()) ) {
                if ( receiveArea > minimumArea ) {
                    if ( interactionRef.getReceiverElement().isCluster() ) {
                        code = InteractionEvaluationCode.SUBDIVIDE_RECEIVER_CLUSTER;
                    }
                    else {
                        code = InteractionEvaluationCode.REGULAR_SUBDIVIDE_RECEIVER;
                    }
                }
            }
            else {
                if ( interactionRef.getSourceElement().isCluster() ) {
                    code = InteractionEvaluationCode.SUBDIVIDE_SOURCE_CLUSTER;
                }
                else if ( interactionRef.getSourceElement().getArea() > minimumArea ) {
                    code = InteractionEvaluationCode.REGULAR_SUBDIVIDE_SOURCE;
                }
            }
        }
        return code;
    }


    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction.release`.
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call.
    private static void hierarchicRefinementComputeLightTransport(
        Interaction interactionRef,
        ScratchVisibilityWorkspace scratchRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        receiverLightTransport(interactionRef, scratchRef, null, null, galerkinStateRef, epsilon);
        sourceLightTransport(interactionRef, galerkinStateRef);
    }

    /**
    The part of light transport that writes the receiver: the number of
    effectively used radiance coefficients and the received radiance. It reads
    only the source radiance (frozen during gathering). What the plan, when given,
    holds is used instead of computing it (see planClusterTransport)
    */
    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction.release`.
    /// BORROW: `scratchRef`, `planRef`, `samplePoolsRef`, `galerkinStateRef`: valid during the
    /// call.
    private static void receiverLightTransport(
        Interaction interactionRef,
        ScratchVisibilityWorkspace scratchRef,
        ClusterTransportPlan planRef,
        ArrayList<ArrayList<ElementSamples>> samplePoolsRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        int a = Math.min(interactionRef.getNumberOfBasisFunctionsOnReceiver(), interactionRef.getReceiverElement().getBasisSize());
        int b = Math.min(interactionRef.getNumberOfBasisFunctionsOnSource(), interactionRef.getSourceElement().getBasisSize());
        if ( a > interactionRef.getReceiverElement().getBasisUsed() ) {
            interactionRef.getReceiverElement().setBasisUsed((byte)a);
        }

        /// BORROW: result of `GalerkinElement.getRadiance`, result of
        /// `GalerkinElement.getUnShotRadiance`, `linkClusterRad`; valid in this method.
        ColorRgbCell[] srcRadRef;
        if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
            srcRadRef = interactionRef.getSourceElement().getUnShotRadiance();
        }
        else {
            srcRadRef = interactionRef.getSourceElement().getRadiance();
        }

        ColorRgb linkClusterRad = new ColorRgb();
        if ( interactionRef.getSourceElement().isCluster() && interactionRef.getSourceElement() != interactionRef.getReceiverElement() ) {
            if ( planRef != null && planRef.hasSourceRadiance() ) {
                linkClusterRad = planRef.getSourceRadiance();
            }
            else {
                linkClusterRad = ClusterTraversalStrategy.sourceClusterRadiance(interactionRef, scratchRef, galerkinStateRef, epsilon);
            }
            // C++ points srcRad at the local linkClusterRad
            srcRadRef = ColorRgbCell.newArray(1);
            srcRadRef[0].set(linkClusterRad);
        }

        if ( interactionRef.getReceiverElement().isCluster() && interactionRef.getSourceElement() != interactionRef.getReceiverElement() ) {
            if ( planRef != null && planRef.hasReceiverSamples() ) {
                ClusterTraversalStrategy.gatherRadianceFromSamples(
                    interactionRef, srcRadRef, planRef.getPixelArea(),
                    samplePoolsRef.get(planRef.getPool()), planRef.getFirstSample(), planRef.getNumberOfSamples());
            }
            else {
                ClusterTraversalStrategy.gatherRadiance(interactionRef, srcRadRef, scratchRef, galerkinStateRef, epsilon);
            }
        }
        else {
            /// BORROW: result of `GalerkinElement.getReceivedRadiance`; valid in this method.
            ColorRgbCell[] rcvRadRef = interactionRef.getReceiverElement().getReceivedRadiance();
            if ( interactionRef.getNumberOfBasisFunctionsOnReceiver() == 1
                && interactionRef.getNumberOfBasisFunctionsOnSource() == 1 ) {
                rcvRadRef[0].set(rcvRadRef[0].addScaled(interactionRef.getK(0), srcRadRef[0]));
            }
            else {
                for ( int alpha = 0; alpha < a; alpha++ ) {
                    for ( int beta = 0; beta < b; beta++ ) {
                        rcvRadRef[alpha].set(rcvRadRef[alpha].addScaled(interactionRef.getK(alpha * interactionRef.getNumberOfBasisFunctionsOnSource() + beta), srcRadRef[beta]));
                    }
                }
            }
        }

        if ( galerkinStateRef.getImportanceDriven() != 0
             && galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
            double K = interactionRef.getK(0);
            ColorRgb srcRho = new ColorRgb();
            if ( interactionRef.getSourceElement().isCluster() ) {
                srcRho = new ColorRgb(1.0, 1.0, 1.0);
            }
            else {
                srcRho = interactionRef.getSourceElement().getGalerkinState().topLevelElement(interactionRef.getSourceElement().getFaceIndex()).getRd().toColorRgb();
            }
            /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
            GalerkinElement potentialReceiverRef = interactionRef.getReceiverElement();
            potentialReceiverRef.setReceivedPotential(potentialReceiverRef.getReceivedPotential() +
                (K * hierarchicRefinementColorToError(srcRho) * interactionRef.getSourceElement().getUnShotPotential()));
        }
    }

    /**
    The part of light transport that writes the source: the number of effectively
    used radiance coefficients and, for importance-driven gathering, the received
    potential. It reads only the receiver potential (frozen during gathering)
    */
    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call.
    private static void sourceLightTransport(
        Interaction interactionRef,
        GalerkinState galerkinStateRef)
    {
        int b = Math.min(interactionRef.getNumberOfBasisFunctionsOnSource(), interactionRef.getSourceElement().getBasisSize());
        if ( b > interactionRef.getSourceElement().getBasisUsed() ) {
            interactionRef.getSourceElement().setBasisUsed((byte)b);
        }

        if ( galerkinStateRef.getImportanceDriven() != 0 ) {
            if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL
                 || galerkinStateRef.isJacobi() ) {
                double K = interactionRef.getK(0);
                ColorRgb rcvRho = new ColorRgb();
                if ( interactionRef.getReceiverElement().isCluster() ) {
                    rcvRho = new ColorRgb(1.0, 1.0, 1.0);
                }
                else {
                    rcvRho = interactionRef.getReceiverElement().getGalerkinState().topLevelElement(interactionRef.getReceiverElement().getFaceIndex()).getRd().toColorRgb();
                }
                /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
                GalerkinElement potentialReceiverRef = interactionRef.getSourceElement();
                potentialReceiverRef.setReceivedPotential(potentialReceiverRef.getReceivedPotential() +
                    (K * hierarchicRefinementColorToError(rcvRho) * interactionRef.getReceiverElement().getPotential()));
            }
            else if ( galerkinStateRef.getGalerkinIterationMethod() != GalerkinIterationMethod.SOUTH_WELL ) {
                Logger.reportMessage(null, Logger.FATAL_ERROR, "hierarchicRefinementComputeLightTransport", "Did you introduce a new iteration method or so??");
            }
        }
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call.
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the hierarchy of its patch or
    /// cluster, kept in the new link; released with the hierarchy.
    private static int hierarchicRefinementCreateSubdivisionLink(
        GalerkinCandidateList candidatesListRef,
        GalerkinElement receiverElementRef,
        GalerkinElement sourceElementRef,
        Interaction interactionRef,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        interactionRef.setReceiverElement(receiverElementRef);
        interactionRef.setSourceElement(sourceElementRef);

        if ( interactionRef.getReceiverElement().isCluster() ) {
            interactionRef.setNumberOfBasisFunctionsOnReceiver((byte)1);
        } else {
            interactionRef.setNumberOfBasisFunctionsOnReceiver(receiverElementRef.getBasisSize());
        }

        if ( interactionRef.getSourceElement().isCluster() ) {
            interactionRef.setNumberOfBasisFunctionsOnSource((byte)1);
        } else {
            interactionRef.setNumberOfBasisFunctionsOnSource(sourceElementRef.getBasisSize());
        }

        boolean isSceneGeometry = (candidatesListRef == galerkinStateRef.getSceneWorld());
        boolean isClusteredGeometry = (candidatesListRef == galerkinStateRef.getClusterWorld());
        FormFactorStrategy.computeAreaToAreaFormFactorVisibility( workspaceRef.getVisibilityWorkspace(), workspaceRef.getFormFactorWorkspace(), candidatesListRef, isSceneGeometry, isClusteredGeometry, interactionRef, galerkinStateRef, epsilon);

        // Warnings kept by a parallel worker become events, in their order
        /// BORROW: result of `RefinementWorkspace.getRecord`; valid in this method.
        RefinementRecord recordRef = workspaceRef.getRecord();
        if ( recordRef != null ) {
            /// BORROW: result of `RefinementRecord.getNodesTooClose`; valid in this method.
            ArrayList<GalerkinElement> pairsRef = recordRef.getNodesTooClose();
            for ( int i = 0; i + 1 < pairsRef.size(); i += 2 ) {
                recordRef.getEvents().add(RefinementEvent.nodesTooClose(pairsRef.get(i), pairsRef.get(i + 1)));
            }
            pairsRef.clear();
        }

        return interactionRef.getVisibility() != 0 ? 1 : 0;
    }

    /// BORROW: `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid during the call.
    private static void hierarchicRefinementStoreInteraction(
        Interaction interactionRef,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef)
    {
        /// BORROW: result of `RefinementWorkspace.getRecord`; valid in this method.
        RefinementRecord recordRef = workspaceRef.getRecord();
        if ( recordRef != null ) {
            // Parallel Jacobi: counted, stored and transported over when committed
            recordRef.getEvents().add(RefinementEvent.newLink(Interaction.uncountedDuplicate(interactionRef)));
            return;
        }

        /// BORROW: result of `Interaction.interactionDuplicate`; valid in this method.
        Interaction newInteractionRef = Interaction.interactionDuplicate(interactionRef);
        if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
            interactionRef.getSourceElement().addInteraction(newInteractionRef);
        } else {
            interactionRef.getReceiverElement().addInteraction(newInteractionRef);
        }
    }

    /**
    Regular subdivision of a surface element. Parallel Jacobi workers take the
    shared lock (subdivision is idempotent, and the children only depend on the
    frozen state of the parent) and record the event: the ids of new children are
    0 until the commit gives them the ids of the serial order
    */
    /// ARENA: `elementRef`: element of the `GalerkinElementTable` of the state; released with its
    /// tree by the solver.
    /// BORROW: `workspaceRef`: valid during the call.
    private static void regularSubDivide(GalerkinElement elementRef, RefinementWorkspace workspaceRef, double epsilon) {
        /// BORROW: result of `RefinementWorkspace.getSubdivisionLock`; valid in this method.
        ReentrantLock lockRef = workspaceRef.getSubdivisionLock();
        if ( lockRef == null ) {
            elementRef.regularSubDivide(epsilon);
            return;
        }

        lockRef.lock();
        try {
            if ( elementRef.getRegularSubElements() == null ) {
                elementRef.regularSubDivide(epsilon);
                for ( int i = 0; i < 4; i++ ) {
                    elementRef.getRegularSubElements()[i].setId(0);
                }
            }
        }
        finally {
            lockRef.unlock();
        }
        workspaceRef.getRecord().getEvents().add(RefinementEvent.subdivision(elementRef));
    }

    /**
    Creates the interaction between the receiver and the source (sub-elements of
    a refined interaction), refines it and, if it needs no further refinement,
    stores it. A parallel Jacobi worker may instead leave it to another worker as
    a new task: the FORK event keeps its place in the serial order
    */
    /// BORROW: `candidatesListRef`: kept in attribute `candidatesListRef` (see its owner).
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the `GalerkinElementTable` of
    /// the state; released with its tree by the solver.
    /// BORROW: `galerkinStateRef`, `workspaceRef`: valid during the call.
    private static void refineOrForkSubInteraction(
        GalerkinCandidateList candidatesListRef,
        GalerkinElement receiverElementRef,
        GalerkinElement sourceElementRef,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        /// BORROW: result of `RefinementWorkspace.getScheduler`; valid in this method.
        RefinementScheduler schedulerRef = workspaceRef.getScheduler();
        if ( schedulerRef != null && schedulerRef.wantsMoreTasks() ) {
            final long task = schedulerRef.fork(new RefinementTask(receiverElementRef, sourceElementRef, candidatesListRef));
            workspaceRef.getRecord().getEvents().add(RefinementEvent.fork(task));
            return;
        }
        refineSubInteraction(candidatesListRef, receiverElementRef, sourceElementRef, galerkinStateRef, workspaceRef, epsilon);
    }

    /// BORROW: `candidatesListRef`, `receiverElementRef`, `sourceElementRef`, `galerkinStateRef`,
    /// `workspaceRef`: valid during the call.
    private static void refineSubInteraction(
        GalerkinCandidateList candidatesListRef,
        GalerkinElement receiverElementRef,
        GalerkinElement sourceElementRef,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        /// BORROW: result of `Interaction.createWork`; valid in this method.
        Interaction subInteractionRef = Interaction.createWork(galerkinStateRef);

        /// BORROW: parameter `candidatesListRef`; valid in this method.
        GalerkinCandidateList[] candidatesRef = new GalerkinCandidateList[] {candidatesListRef};
        if ( hierarchicRefinementCreateSubdivisionLink(
                candidatesRef[0],
                receiverElementRef,
                sourceElementRef,
                subInteractionRef,
                galerkinStateRef,
                workspaceRef, epsilon) != 0
            && !refineRecursive(candidatesRef, subInteractionRef, galerkinStateRef, workspaceRef, epsilon) ) {
            hierarchicRefinementStoreInteraction(subInteractionRef, galerkinStateRef, workspaceRef);
        }

        Interaction.releaseWork(subInteractionRef);
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call.
    private static void hierarchicRefinementRegularSubdivideSource(
        GalerkinCandidateList[] candidatesListRef,
        Interaction interactionRef,
        boolean isClusteredGeometry,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        /// BORROW: element of `candidatesListRef`; valid in this method.
        GalerkinCandidateList backupRef = candidatesListRef[0];
        hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = interactionRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = interactionRef.getReceiverElement();

        regularSubDivide(sourceElementRef, workspaceRef, epsilon);
        for ( int i = 0; i < 4; i++ ) {
            /// BORROW: element of `getRegularSubElements`; valid in this method.
            GalerkinElement childRef = sourceElementRef.getRegularSubElements()[i];
            refineOrForkSubInteraction(candidatesListRef[0], receiverElementRef, childRef, galerkinStateRef, workspaceRef, epsilon);
        }
        hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
        candidatesListRef[0] = backupRef;
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call.
    private static void hierarchicRefinementRegularSubdivideReceiver(
        GalerkinCandidateList[] candidatesListRef,
        Interaction interactionRef,
        boolean isClusteredGeometry,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        /// BORROW: element of `candidatesListRef`; valid in this method.
        GalerkinCandidateList backupRef = candidatesListRef[0];
        hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = interactionRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = interactionRef.getReceiverElement();

        regularSubDivide(receiverElementRef, workspaceRef, epsilon);
        for ( int i = 0; i < 4; i++ ) {
            /// BORROW: element of `getRegularSubElements`; valid in this method.
            GalerkinElement childRef = receiverElementRef.getRegularSubElements()[i];
            refineOrForkSubInteraction(candidatesListRef[0], childRef, sourceElementRef, galerkinStateRef, workspaceRef, epsilon);
        }
        hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
        candidatesListRef[0] = backupRef;
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call.
    private static void hierarchicRefinementSubdivideSourceCluster(
        GalerkinCandidateList[] candidatesListRef,
        Interaction interactionRef,
        boolean isClusteredGeometry,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        /// BORROW: element of `candidatesListRef`; valid in this method.
        GalerkinCandidateList backupRef = candidatesListRef[0];
        hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = interactionRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = interactionRef.getReceiverElement();

        for ( int i = 0;
              sourceElementRef.getIrregularSubElements() != null && i < sourceElementRef.getIrregularSubElements().size();
              i++ ) {
            /// BORROW: element of a list; valid in this method.
            GalerkinElement childElementRef = sourceElementRef.getIrregularSubElements().get(i);
            if ( !childElementRef.isCluster() ) {
                PlanarFace theFace = childElementRef.getFace();
                if ( (receiverElementRef.isCluster()
                        && receiverElementRef.getClusterBounds().isBehindPlane(theFace.getNormal(), theFace.getPlaneConstant()))
                    || (!receiverElementRef.isCluster() && !receiverElementRef.getFace().facing(theFace)) ) {
                    continue;
                }
            }
            refineOrForkSubInteraction(candidatesListRef[0], receiverElementRef, childElementRef, galerkinStateRef, workspaceRef, epsilon);
        }
        hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
        candidatesListRef[0] = backupRef;
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call.
    private static void hierarchicRefinementSubdivideReceiverCluster(
        GalerkinCandidateList[] candidatesListRef,
        Interaction interactionRef,
        boolean isClusteredGeometry,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        /// BORROW: element of `candidatesListRef`; valid in this method.
        GalerkinCandidateList backupRef = candidatesListRef[0];
        hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = interactionRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = interactionRef.getReceiverElement();

        for ( int i = 0;
              receiverElementRef.getIrregularSubElements() != null && i < receiverElementRef.getIrregularSubElements().size();
              i++ ) {
            /// BORROW: element of a list; valid in this method.
            GalerkinElement childRef = receiverElementRef.getIrregularSubElements().get(i);
            if ( !childRef.isCluster() ) {
                PlanarFace theFace = childRef.getFace();
                if ( (sourceElementRef.isCluster()
                        && sourceElementRef.getClusterBounds().isBehindPlane(theFace.getNormal(), theFace.getPlaneConstant()))
                    || (!sourceElementRef.isCluster() && !sourceElementRef.getFace().facing(theFace)) ) {
                    continue;
                }
            }
            refineOrForkSubInteraction(candidatesListRef[0], childRef, sourceElementRef, galerkinStateRef, workspaceRef, epsilon);
        }
        hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
        candidatesListRef[0] = backupRef;
    }

    /// BORROW: `candidatesListRef`, `galerkinStateRef`, `workspaceRef`: valid during the call.
    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction.release`.
    private static boolean refineRecursive(
        GalerkinCandidateList[] candidatesListRef,
        Interaction interactionRef,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        boolean refined = false;

        boolean isClusteredGeometry = (candidatesListRef[0] == galerkinStateRef.getClusterWorld());
        switch ( hierarchicRefinementEvaluateInteraction(interactionRef, workspaceRef.getScratchVisibilityWorkspace(), galerkinStateRef, epsilon) ) {
            case ACCURATE_ENOUGH:
                // A parallel Jacobi worker leaves light transport to the commit
                if ( workspaceRef.getRecord() == null ) {
                    hierarchicRefinementComputeLightTransport(interactionRef, workspaceRef.getScratchVisibilityWorkspace(), galerkinStateRef, epsilon);
                }
                refined = false;
                break;
            case REGULAR_SUBDIVIDE_SOURCE:
                hierarchicRefinementRegularSubdivideSource(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
                refined = true;
                break;
            case REGULAR_SUBDIVIDE_RECEIVER:
                hierarchicRefinementRegularSubdivideReceiver(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
                refined = true;
                break;
            case SUBDIVIDE_SOURCE_CLUSTER:
                hierarchicRefinementSubdivideSourceCluster(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
                refined = true;
                break;
            case SUBDIVIDE_RECEIVER_CLUSTER:
                hierarchicRefinementSubdivideReceiverCluster(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
                refined = true;
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "refineRecursive", "Invalid result from hierarchicRefinementEvaluateInteraction()");
        }

        return refined;
    }

    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction.release`.
    /// BORROW: `galerkinStateRef`, `workspaceRef`: valid during the call.
    private static boolean refineInteraction(
        Interaction interactionRef,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        /// BORROW: result of `GalerkinState.getClusterWorld`; valid in this method.
        GalerkinCandidateList candidateOccluderListRef = galerkinStateRef.getClusterWorld();

        if ( galerkinStateRef.getExactVisibility() != 0 && interactionRef.getVisibility() == (byte)255 ) {
            candidateOccluderListRef = null;
        }

        GalerkinCandidateList[] arr = new GalerkinCandidateList[] {candidateOccluderListRef};
        return refineRecursive(arr, interactionRef, galerkinStateRef, workspaceRef, epsilon);
    }

    /// BORROW: `parentElementRef`, `galerkinStateRef`: valid during the call.
    public static void refineInteractions(
        GalerkinElement parentElementRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        prepareRefinementIterationState(galerkinStateRef);
        RefinementWorkspace workspace = new RefinementWorkspace(
            galerkinStateRef.getVisibilityWorkspace(),
            galerkinStateRef.getFormFactorWorkspace(),
            galerkinStateRef.getScratchVisibilityWorkspace(),
            null,
            null,
            null);
        refineInteractionsRecursive(parentElementRef, galerkinStateRef, workspace, epsilon);
    }

    /// BORROW: `parentElementRef`, `galerkinStateRef`, `workspaceRef`: valid during the call.
    private static void refineInteractionsRecursive(
        GalerkinElement parentElementRef,
        GalerkinState galerkinStateRef,
        RefinementWorkspace workspaceRef,
        double epsilon)
    {
        for ( int i = 0;
              parentElementRef.getIrregularSubElements() != null && i < parentElementRef.getIrregularSubElements().size();
              i++ ) {
            refineInteractionsRecursive(
                parentElementRef.getIrregularSubElements().get(i),
                galerkinStateRef,
                workspaceRef, epsilon);
        }

        if ( parentElementRef.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                refineInteractionsRecursive(
                    parentElementRef.getRegularSubElements()[i],
                    galerkinStateRef,
                    workspaceRef, epsilon);
            }
        }

        // Refined interactions are removed with order-preserving in-place compaction
        // to avoid one temporary list plus O(n) remove(Object) scans per element.
        // Only the interactions present when the loop starts are refined: the links
        // that their refinement stores in this same list (the receiver kept, the
        // source subdivided) already had their light transport when created. The
        // original RenderPark prepends them (InteractionListAdd), out of the
        // iteration's way; this list appends them, so they are kept but not
        // visited, or their light would be transported twice in the iteration
        final int numberOfInteractions = parentElementRef.getNumberOfInteractions();
        int writeIndex = 0;
        for ( int readIndex = 0; readIndex < parentElementRef.getNumberOfInteractions(); readIndex++ ) {
            /// BORROW: result of `GalerkinElement.getInteraction`; valid in this method.
            Interaction interactionRef = parentElementRef.getInteraction(readIndex);
            if ( readIndex < numberOfInteractions && refineInteraction(interactionRef, galerkinStateRef, workspaceRef, epsilon) ) {
                Interaction.interactionDestroy(interactionRef);
            } else {
                if ( writeIndex != readIndex ) {
                    parentElementRef.setInteraction(writeIndex, interactionRef);
                }
                writeIndex++;
            }
        }
        parentElementRef.truncateInteractions(writeIndex);
    }

    /*
    Parallel Jacobi refinement.
    With Jacobi iterations, refinement only reads state frozen during the
    iteration (radiance, potential, reflectivity, error thresholds), so the
    refinement of each interaction is independent of the others, except for what
    it changes: received radiance and potential (light transport), interaction
    lists (new links), the regular subdivision of elements and their ids, the
    shadow ray counters and the warnings. The workers refine and compute form
    factors with their own scratch and record those changes; the commit then does
    them in the order of the serial refinement (refineInteractionsRecursive), so
    that every floating point sum and every list is the serial one.
    Interactions are those of the element lists when the iteration starts, in the
    serial post-order. Neither the serial refinement nor the commit visits the links
    that an element's own refinement appends to its list (receiver kept, source
    subdivided): their light transport was done when they were created.
    Threads are java.lang.Thread (the C++ port uses VITRAL's java::Thread mirror).
    */

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static boolean parallelRefinementSupported(GalerkinState galerkinStateRef) {
        return (galerkinStateRef.getClusteringStrategy() == GalerkinClusteringStrategy.ISOTROPIC
                || galerkinStateRef.getClusteringStrategy() == GalerkinClusteringStrategy.Z_VISIBILITY)
            && galerkinStateRef.getShaftCullMode() == GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING
            && galerkinStateRef.getMultiResolutionVisibility() == 0;
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static int numberOfRefinementThreads(GalerkinState galerkinStateRef) {
        int threads = galerkinStateRef.getNumberOfThreads();
        if ( threads <= 0 ) {
            threads = Runtime.getRuntime().availableProcessors();
        }
        return threads < 1 ? 1 : threads;
    }

    /**
    Collects, in the order of refineInteractionsRecursive, the elements having
    interactions and their interactions
    */
    /// ARENA: `parentElementRef`: element of the `GalerkinElementTable` of the state; released with
    /// its tree by the solver.
    /// BORROW: `groupsRef`, `itemsRef`: valid during the call.
    private static void collectRefinementItems(
        GalerkinElement parentElementRef,
        ArrayList<RefinementGroup> groupsRef,
        ArrayList<Interaction> itemsRef)
    {
        for ( int i = 0;
              parentElementRef.getIrregularSubElements() != null && i < parentElementRef.getIrregularSubElements().size();
              i++ ) {
            collectRefinementItems(
                parentElementRef.getIrregularSubElements().get(i), groupsRef, itemsRef);
        }

        if ( parentElementRef.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                collectRefinementItems(
                    parentElementRef.getRegularSubElements()[i], groupsRef, itemsRef);
            }
        }

        final int numberOfInteractions = parentElementRef.getNumberOfInteractions();
        if ( numberOfInteractions > 0 ) {
            groupsRef.add(new RefinementGroup(parentElementRef, itemsRef.size(), numberOfInteractions));
            for ( int i = 0; i < numberOfInteractions; i++ ) {
                itemsRef.add(parentElementRef.getInteraction(i));
            }
        }
    }

    /**
    Runs body(w) for w = 0 .. numberOfThreads - 1, each in its own thread, and
    waits for all
    */
    private static void runWorkers(int numberOfThreads, IntConsumer body) {
        final Thread[] threads = new Thread[numberOfThreads];
        final AtomicReference<Throwable> failure = new AtomicReference<>(null);
        for ( int w = 0; w < numberOfThreads; w++ ) {
            final int worker = w;
            threads[w] = new Thread(() -> {
                try {
                    body.accept(worker);
                }
                catch ( Throwable error ) {
                    failure.compareAndSet(null, error);
                }
            });
        }
        for ( int w = 0; w < numberOfThreads; w++ ) {
            threads[w].start();
        }
        for ( int w = 0; w < numberOfThreads; w++ ) {
            boolean joined = false;
            while ( !joined ) {
                try {
                    threads[w].join();
                    joined = true;
                }
                catch ( InterruptedException interruption ) {
                    // Keep waiting: the workers use shared state until they end
                }
            }
        }
        if ( failure.get() != null ) {
            failure.get().printStackTrace();
            Logger.reportMessage(null, Logger.FATAL_ERROR, "runWorkers", "A parallel Jacobi worker failed: " + failure.get());
        }
    }

    /**
    Worker owning the light transport writes of an element. The C++ port hashes
    the element's address; Java hashes its id (unique once the commit is done)
    */
    /// BORROW: `elementRef`: valid during the call.
    private static int ownerOf(GalerkinElement elementRef, int numberOfThreads) {
        long x = ((long)elementRef.getId() & 0xFFFFFFFFL) * 0x9E3779B97F4A7C15L;
        return (int)((x >>> 32) % numberOfThreads);
    }

    /**
    Java adaptation: a growable list of int, as the C++ ArrayList<int> (without
    boxing every index of the light transport partitions)
    */
    private static final class IntList {
        private int[] values = new int[16];
        private int size = 0;

        void add(int value) {
            if ( size == values.length ) {
                values = Arrays.copyOf(values, 2 * size);
            }
            values[size++] = value;
        }

        int size() {
            return size;
        }

        int get(int index) {
            return values[index];
        }
    }

    /**
    Light transport over the interactions, as if done one after the other in
    their order. Each element gets its sums in that order: the interactions are
    partitioned by the element written (receiver, then in a second pass source),
    keeping their order inside each part, and each part goes to one worker.
    With a clustering strategy other than isotropic, light transport to a receiver
    cluster writes the surface elements in it, which other receivers (the clusters
    containing it, or contained in it) write too, so it is done serially, with the
    solver's scratch visibility workspace; with Z-visibility, its renderings are
    made ahead in parallel (applyClusterLightTransports).
    */
    /// BORROW: `transportsRef`, `galerkinStateRef`: valid during the call.
    private static void applyLightTransports(
        ArrayList<Interaction> transportsRef,
        GalerkinState galerkinStateRef,
        int numberOfThreads,
        double epsilon)
    {
        final int n = transportsRef.size();
        if ( numberOfThreads > 1 && galerkinStateRef.getClusteringStrategy() == GalerkinClusteringStrategy.Z_VISIBILITY ) {
            applyClusterLightTransports(transportsRef, galerkinStateRef, numberOfThreads, epsilon);
            return;
        }
        if ( numberOfThreads <= 1 || n < 4096 || galerkinStateRef.getClusteringStrategy() != GalerkinClusteringStrategy.ISOTROPIC ) {
            for ( int i = 0; i < n; i++ ) {
                hierarchicRefinementComputeLightTransport(transportsRef.get(i), galerkinStateRef.getScratchVisibilityWorkspace(), galerkinStateRef, epsilon);
            }
            return;
        }

        // parts[slice * W + owner]: indices of the slice's interactions, in order
        final int W = numberOfThreads;
        final IntList[] receiverParts = new IntList[W * W];
        final IntList[] sourceParts = new IntList[W * W];
        for ( int i = 0; i < W * W; i++ ) {
            receiverParts[i] = new IntList();
            sourceParts[i] = new IntList();
        }
        final int sliceSize = (n + W - 1) / W;
        runWorkers(W, slice -> {
            final int first = slice * sliceSize;
            final int end = Math.min(first + sliceSize, n);
            for ( int i = first; i < end; i++ ) {
                /// BORROW: element of `transportsRef`; valid in this method.
                Interaction interactionRef = transportsRef.get(i);
                receiverParts[slice * W + ownerOf(interactionRef.getReceiverElement(), W)].add(i);
                sourceParts[slice * W + ownerOf(interactionRef.getSourceElement(), W)].add(i);
            }
        });
        runWorkers(W, owner -> {
            for ( int slice = 0; slice < W; slice++ ) {
                /// BORROW: element of `receiverParts`; valid in this method.
                IntList partRef = receiverParts[slice * W + owner];
                for ( int k = 0; k < partRef.size(); k++ ) {
                    receiverLightTransport(transportsRef.get(partRef.get(k)), null, null, null, galerkinStateRef, epsilon);
                }
            }
        });
        runWorkers(W, owner -> {
            for ( int slice = 0; slice < W; slice++ ) {
                /// BORROW: element of `sourceParts`; valid in this method.
                IntList partRef = sourceParts[slice * W + owner];
                for ( int k = 0; k < partRef.size(); k++ ) {
                    sourceLightTransport(transportsRef.get(partRef.get(k)), galerkinStateRef);
                }
            }
        });
    }

    /**
    Computes ahead, in the plan, what the light transport over the interaction
    takes from the scratch visibility renderer (Z-visibility clustering): the
    radiance of a source cluster and the samples of a receiver cluster seen from
    outside. It reads only state frozen during the iteration.
    Java adaptation: pixelArea is the worker's out-parameter scratch for
    ClusterTraversalStrategy.receiverSamples
    */
    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`, `samplePoolRef`, `planRef`:
    /// valid during the call.
    private static void planClusterTransport(
        Interaction interactionRef,
        ScratchVisibilityWorkspace scratchRef,
        GalerkinState galerkinStateRef,
        int pool,
        ArrayList<ElementSamples> samplePoolRef,
        double[] pixelArea,
        ClusterTransportPlan planRef,
        double epsilon)
    {
        if ( interactionRef.getSourceElement() == interactionRef.getReceiverElement() ) {
            return;
        }
        if ( interactionRef.getSourceElement().isCluster() ) {
            planRef.setSourceRadiance(ClusterTraversalStrategy.sourceClusterRadiance(interactionRef, scratchRef, galerkinStateRef, epsilon));
        }
        if ( interactionRef.getReceiverElement().isCluster()
          && ClusterTraversalStrategy.receiverSamples(interactionRef, scratchRef, galerkinStateRef, pixelArea, epsilon) ) {
            final ArrayList<ElementSamples> visible = scratchRef.getVisibleElements();
            planRef.setReceiverSamples(pixelArea[0], pool, samplePoolRef.size(), visible.size());
            for ( int i = 0; i < visible.size(); i++ ) {
                samplePoolRef.add(visible.get(i));
            }
        }
    }

    /**
    Light transport over the interactions with Z-visibility clustering, as if
    done one after the other in their order. In batches, the workers first render
    what each interaction needs into their own scratch visibility workspaces
    (planClusterTransport); then the transport sums are done serially, in order,
    from those plans.
    Java adaptation: the plans of one batch are reused (reset) by the next,
    where the C++ port allocates them per batch
    */
    /// BORROW: `transportsRef`, `galerkinStateRef`: valid during the call.
    private static void applyClusterLightTransports(
        ArrayList<Interaction> transportsRef,
        GalerkinState galerkinStateRef,
        int numberOfThreads,
        double epsilon)
    {
        final int n = transportsRef.size();
        final int batchSize = 16384;
        /// OWN: used only in this method; released at its end.
        final ScratchVisibilityWorkspace[] workspaces = new ScratchVisibilityWorkspace[numberOfThreads];
        // The samples the plans of each worker count; cleared, keeping their
        // storage, from one batch to the next
        /// OWN: used only in this method; released at its end.
        final ArrayList<ArrayList<ElementSamples>> samplePools = new ArrayList<>(numberOfThreads);
        for ( int w = 0; w < numberOfThreads; w++ ) {
            workspaces[w] = new ScratchVisibilityWorkspace(galerkinStateRef.getScratchFrameBufferSize());
            samplePools.add(new ArrayList<>());
        }
        /// OWN: used only in this method; released at its end.
        final ClusterTransportPlan[] plans = new ClusterTransportPlan[Math.min(batchSize, n)];
        for ( int i = 0; i < plans.length; i++ ) {
            plans[i] = new ClusterTransportPlan();
        }
        for ( int batchFirst = 0; batchFirst < n; batchFirst += batchSize ) {
            final int first = batchFirst;
            final int end = Math.min(first + batchSize, n);
            for ( int i = first; i < end; i++ ) {
                plans[i - first].reset();
            }
            final AtomicLong next = new AtomicLong(first);
            runWorkers(numberOfThreads, w -> {
                final ArrayList<ElementSamples> samplePool = samplePools.get(w);
                final double[] pixelArea = new double[1];
                samplePool.clear();
                for ( long i = next.getAndAdd(1); i < end; i = next.getAndAdd(1) ) {
                    planClusterTransport(
                        transportsRef.get((int)i), workspaces[w], galerkinStateRef, w, samplePool, pixelArea, plans[(int)i - first], epsilon);
                }
            });
            for ( int i = first; i < end; i++ ) {
                receiverLightTransport(
                    transportsRef.get(i), galerkinStateRef.getScratchVisibilityWorkspace(), plans[i - first], samplePools, galerkinStateRef, epsilon);
                sourceLightTransport(transportsRef.get(i), galerkinStateRef);
            }
        }
    }

    /**
    Does what the refinement task recorded, in its order: ids for new children,
    warnings, counting and storing each new link with its receiver, and the events
    of the tasks it forked, where it forked them. The interactions to transport
    light over (new links, and the interaction itself when it was not refined)
    are appended to transports, in the serial order.
    @return true when the task was a top-level interaction that was refined, so
    that it is to be destroyed
    */
    /// BORROW: `schedulerRef`, `taskRef`, `recordsRef`, `transportsRef`, `nextElementIdRef`: valid
    /// during the call.
    private static boolean commitRefinementTask(
        RefinementScheduler schedulerRef,
        RefinementTask taskRef,
        RefinementRecord[] recordsRef,
        ArrayList<Interaction> transportsRef,
        int[] nextElementIdRef)
    {
        /// BORROW: result of `RefinementRecord.getEvents`; valid in this method.
        ArrayList<RefinementEvent> eventsRef = recordsRef[taskRef.getWorker()].getEvents();

        for ( long i = taskRef.getFirstEvent(); i < taskRef.getEndEvent(); i++ ) {
            RefinementEvent event = eventsRef.get((int)i);
            switch ( event.getKind() ) {
                case SUBDIVISION: {
                    /// BORROW: result of `GalerkinElement.getRegularSubElements`; valid in this
                    /// method.
                    GalerkinElement[] childrenRef = event.getReceiver().getRegularSubElements();
                    for ( int j = 0; j < 4; j++ ) {
                        if ( childrenRef[j].getId() == 0 ) {
                            childrenRef[j].setId(nextElementIdRef[0]++);
                        }
                    }
                    break;
                }
                case NODES_TOO_CLOSE:
                    FormFactorStrategy.reportNodesTooClose(event.getReceiver(), event.getSource());
                    break;
                case LINK: {
                    /// BORROW: result of `RefinementEvent.getLink`; valid in this method.
                    Interaction linkRef = event.getLink();
                    Interaction.countCreated(linkRef);
                    transportsRef.add(linkRef);
                    linkRef.getReceiverElement().addInteraction(linkRef);
                    break;
                }
                case FORK:
                    commitRefinementTask(schedulerRef, schedulerRef.getForked(event.getTask()), recordsRef, transportsRef, nextElementIdRef);
                    break;
                default:
                    break;
            }
        }

        if ( taskRef.getInteraction() != null && !taskRef.isRefined() ) {
            transportsRef.add(taskRef.getInteraction());
        }
        return taskRef.isRefined();
    }

    /**
    Same result as refineInteractions with Jacobi iterations, bit for bit, but
    the refinement and form factors of the interactions are computed by
    GalerkinState.numberOfThreads workers, and what they change (light
    transport, new interactions, element ids, warnings) is then committed in
    the serial order. Configurations whose refinement reads or writes shared
    scratch (non isotropic clustering, shaft culling, multi-resolution
    visibility) are refined serially
    */
    /// ARENA: `parentElementRef`: element of the `GalerkinElementTable` of the state; released with
    /// its tree by the solver.
    /// BORROW: `galerkinStateRef`: valid during the call.
    public static void refineInteractionsInParallel(
        GalerkinElement parentElementRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        if ( !parallelRefinementSupported(galerkinStateRef) ) {
            if ( galerkinStateRef.getIterationNumber() <= 1 ) {
                Logger.reportMessage(null, Logger.WARNING, "refineInteractionsInParallel", "Parallel Jacobi needs isotropic or Z-visibility clustering, no shaft culling " + "and no multi-resolution visibility: refining serially");
            }
            refineInteractions(parentElementRef, galerkinStateRef, epsilon);
            return;
        }
        prepareRefinementIterationState(galerkinStateRef);

        // The interactions of the element lists are the items, in the serial order
        final int numberOfThreads = numberOfRefinementThreads(galerkinStateRef);
        ArrayList<RefinementGroup> groups = new ArrayList<>();
        ArrayList<Interaction> items = new ArrayList<>();
        collectRefinementItems(parentElementRef, groups, items);
        /// OWN: handed to `items`.
        ArrayList<RefinementTask> itemTasks = new ArrayList<>(items.size());
        for ( int i = 0; i < items.size(); i++ ) {
            itemTasks.add(new RefinementTask(items.get(i)));
        }
        final long chunk = Math.max(1L, Math.min(64L, items.size() / (8L * numberOfThreads)));
        final RefinementScheduler scheduler = new RefinementScheduler(itemTasks, chunk, 4L * numberOfThreads);

        // Phase 1: workers refine the items, and the sub-interactions subdivisions fork
        final int firstNewElementId = GalerkinElement.getNumberOfElements() + 1;
        final ReentrantLock subdivisionLock = new ReentrantLock();
        /// OWN: used only in this method; released at its end.
        final RefinementRecord[] records = new RefinementRecord[numberOfThreads];
        /// OWN: used only in this method; released at its end.
        final RenderRayStatistics[] shadowStatistics = new RenderRayStatistics[numberOfThreads];
        for ( int w = 0; w < numberOfThreads; w++ ) {
            records[w] = new RefinementRecord();
            shadowStatistics[w] = new RenderRayStatistics();
        }
        runWorkers(numberOfThreads, w -> {
            /// OWN: new workspace of this worker; released at the end of the worker.
            GalerkinVisibilityWorkspace visibilityWorkspace = galerkinStateRef.getVisibility().newWorkspace();
            FormFactorWorkspace formFactorWorkspace = new FormFactorWorkspace(shadowStatistics[w]);
            formFactorWorkspace.setDeferredNodesTooClose(records[w].getNodesTooClose());
            /// OWN: used only in this method, handed to `scratchVisibilityWorkspace`.
            ScratchVisibilityWorkspace scratchVisibilityWorkspace = null;
            if ( galerkinStateRef.getClusteringStrategy() == GalerkinClusteringStrategy.Z_VISIBILITY ) {
                scratchVisibilityWorkspace = new ScratchVisibilityWorkspace(galerkinStateRef.getScratchFrameBufferSize());
            }
            RefinementWorkspace workspace = new RefinementWorkspace(
                visibilityWorkspace,
                formFactorWorkspace,
                scratchVisibilityWorkspace,
                records[w],
                subdivisionLock,
                scheduler);
            /// BORROW: result of `RefinementRecord.getEvents`; valid in this method.
            ArrayList<RefinementEvent> eventsRef = records[w].getEvents();
            try {
                long[] range = new long[2];
                scheduler.startItems();
                while ( scheduler.takeItems(range) ) {
                    for ( long i = range[0]; i < range[1]; i++ ) {
                        /// BORROW: result of `RefinementScheduler.getItem`; valid in this method.
                        RefinementTask taskRef = scheduler.getItem(i);
                        final long firstEvent = eventsRef.size();
                        final boolean refined = refineInteraction(taskRef.getInteraction(), galerkinStateRef, workspace, epsilon);
                        taskRef.setResult(w, firstEvent, eventsRef.size(), refined);
                    }
                }
                scheduler.done();
                /// BORROW: `taskRef`: result of `RefinementScheduler.takeForked`; valid in this
                /// method.
                for ( RefinementTask taskRef = scheduler.takeForked(); taskRef != null; taskRef = scheduler.takeForked() ) {
                    final long firstEvent = eventsRef.size();
                    refineSubInteraction(
                        taskRef.getCandidatesList(),
                        taskRef.getReceiver(),
                        taskRef.getSource(),
                        galerkinStateRef,
                        workspace, epsilon);
                    taskRef.setResult(w, firstEvent, eventsRef.size(), false);
                    scheduler.done();
                }
            }
            catch ( Throwable error ) {
                error.printStackTrace();
                scheduler.fail();
            }
        });
        for ( int w = 0; w < numberOfThreads; w++ ) {
            galerkinStateRef.getShadowStatistics().add(shadowStatistics[w]);
        }
        if ( scheduler.hasFailed() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "refineInteractionsInParallel", "A refinement worker failed");
        }

        // Phase 2: commit in the serial order; light transport is collected, in
        // that order, and done at the end (in parallel, keeping each element's order)
        ArrayList<Interaction> transports = new ArrayList<>();
        int[] nextElementId = new int[] {firstNewElementId};
        for ( int g = 0; g < groups.size(); g++ ) {
            RefinementGroup group = groups.get(g);
            /// BORROW: result of `RefinementGroup.getElement`; valid in this method.
            GalerkinElement elementRef = group.getElement();
            int writeIndex = 0;
            for ( int readIndex = 0; readIndex < elementRef.getNumberOfInteractions(); readIndex++ ) {
                /// BORROW: result of `GalerkinElement.getInteraction`; valid in this method.
                Interaction interactionRef = elementRef.getInteraction(readIndex);
                // A link appended by this element's refinement (readIndex beyond the
                // items) is kept: its light transport was collected when committed
                boolean refined = false;
                if ( readIndex < group.getNumberOfItems() ) {
                    refined = commitRefinementTask(
                        scheduler, scheduler.getItem(group.getFirstItem() + readIndex), records, transports, nextElementId);
                }
                if ( refined ) {
                    Interaction.interactionDestroy(interactionRef);
                }
                else {
                    if ( writeIndex != readIndex ) {
                        elementRef.setInteraction(writeIndex, interactionRef);
                    }
                    writeIndex++;
                }
            }
            elementRef.truncateInteractions(writeIndex);
        }
        applyLightTransports(transports, galerkinStateRef, numberOfThreads, epsilon);

        if ( nextElementId[0] != GalerkinElement.getNumberOfElements() + 1 ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "refineInteractionsInParallel", "Element ids out of the serial order");
        }
    }
}
