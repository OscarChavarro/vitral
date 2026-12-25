package vsdk.toolkit.render.globalIllumination.galerkin.linking;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElementFlags;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinCandidateList;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.ShaftPolygon;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinShaftCullMode;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.Shaft;
import vsdk.toolkit.render.globalIllumination.galerkin.formFactors.FormFactorStrategy;

public class LinkingSimpleStrategy {
    /// BORROW: `galerkinStateRef`, `candidateListRef`, `topElementRef`: valid during the call.
    /// BORROW: `topLevelBoundingBoxRef`: kept in attribute `referenceItem1Ref` (see its owner).
    private static void createInitialLink(
        GalerkinState galerkinStateRef,
        GalerkinRole role,
        GalerkinCandidateList[] candidateListRef,
        GalerkinElement topElementRef,
        AxisAlignedBoundingBox topLevelBoundingBoxRef,
        int face,
        double epsilon)
    {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this method.
        final GalerkinFaceTable facesRef = galerkinStateRef.getFaces();
        if ( !facesRef.getFace(face).facing(topElementRef.getFace()) ) {
            return;
        }

        /// BORROW: `topLevelElementRef`; valid in this method.
        GalerkinElement receiverElementRef = null;
        /// BORROW: `topElementRef`; valid in this method.
        GalerkinElement sourceElementRef = null;
        /// BORROW: result of `GalerkinElement.fromFaceIndex`; valid in this method.
        GalerkinElement topLevelElementRef = GalerkinElement.fromFaceIndex(galerkinStateRef, face);

        switch ( role ) {
            case SOURCE:
                receiverElementRef = topLevelElementRef;
                sourceElementRef = topElementRef;
                break;
            case RECEIVER:
                receiverElementRef = topElementRef;
                sourceElementRef = topLevelElementRef;
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "createInitialLink", "Impossible element role");
        }

        /// BORROW: element of `candidateListRef`; valid in this method.
        GalerkinCandidateList oldCandidateListRef = candidateListRef[0];
        if ( (galerkinStateRef.getExactVisibility() != 0
              || galerkinStateRef.getShaftCullMode() == GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING)
             && oldCandidateListRef != null ) {
            Shaft shaft = new Shaft(facesRef, galerkinStateRef.getGeometries());

            if ( galerkinStateRef.getExactVisibility() != 0 ) {
                if ( receiverElementRef != null && sourceElementRef != null ) {
                    /// OWN: used only in this method; released at its end.
                    ShaftPolygon receiverPolygon = new ShaftPolygon();
                    /// OWN: used only in this method; released at its end.
                    ShaftPolygon sourcePolygon = new ShaftPolygon();
                    receiverElementRef.initPolygon(receiverPolygon);
                    sourceElementRef.initPolygon(sourcePolygon);
                    shaft.constructFromPolygonToPolygon(receiverPolygon, sourcePolygon, epsilon);
                }
            }
            else {
                AxisAlignedBoundingBox boundingBox = facesRef.getBounds(face);
                shaft.constructFromBoundingBoxes(topLevelBoundingBoxRef, boundingBox, epsilon);
            }

            shaft.setShaftOmit(topElementRef.getFaceIndex());
            shaft.setShaftOmit(face);
            /// OWN: new list used as the candidate list during this call; released before it
            /// returns.
            GalerkinCandidateList culled = new GalerkinCandidateList();
            shaft.doCulling(oldCandidateListRef, culled, galerkinStateRef.getShaftCullStrategy(), epsilon);
            candidateListRef[0] = culled;

            if ( shaft.isCut() ) {
                // One face causes full occlusion
                candidateListRef[0] = oldCandidateListRef;
                return;
            }
        }

        /// BORROW: result of `Interaction.createWork`; valid in this method.
        Interaction linkRef = Interaction.createWork(galerkinStateRef);
        linkRef.setReceiverElement(receiverElementRef);
        linkRef.setSourceElement(sourceElementRef);

        if ( receiverElementRef != null ) {
            linkRef.setNumberOfBasisFunctionsOnReceiver(receiverElementRef.getBasisSize());
        }

        if ( sourceElementRef != null ) {
            linkRef.setNumberOfBasisFunctionsOnSource(sourceElementRef.getBasisSize());
        }

        boolean isSceneGeometry = candidateListRef[0] == galerkinStateRef.getSceneWorld();
        boolean isClusteredGeometry = candidateListRef[0] == galerkinStateRef.getClusterWorld();
        /// BORROW: element of `candidateListRef`; valid in this method.
        GalerkinCandidateList geometryListReferencesRef = candidateListRef[0];
        FormFactorStrategy.computeAreaToAreaFormFactorVisibility(
            galerkinStateRef.getVisibilityWorkspace(),
            galerkinStateRef.getFormFactorWorkspace(),
            geometryListReferencesRef,
            isSceneGeometry,
            isClusteredGeometry,
            linkRef,
            galerkinStateRef, epsilon);

        if ( galerkinStateRef.getExactVisibility() != 0
             || galerkinStateRef.getShaftCullMode() == GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING ) {
            candidateListRef[0] = oldCandidateListRef;
        }

        if ( (linkRef.getVisibility() & 0xFF) > 0 ) {
            /// BORROW: result of `Interaction.interactionDuplicate`; valid in this method.
            Interaction newLinkRef = Interaction.interactionDuplicate(linkRef);

            // Store interactions with the source patch for the progressive radiosity
            // method and with the receiving patch for gathering methods.
            if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
                if ( sourceElementRef != null ) {
                    sourceElementRef.addInteraction(newLinkRef);
                }
            }
            else if ( receiverElementRef != null ) {
                receiverElementRef.addInteraction(newLinkRef);
            }
        }

        Interaction.releaseWork(linkRef);
    }

    /// BORROW: `galerkinStateRef`, `candidateListRef`, `topElementRef`: valid during the call.
    /// BORROW: `topLevelBoundingBoxRef`: kept in attribute `referenceItem1Ref` (see its owner).
    private static void geometryLink(
        GalerkinState galerkinStateRef,
        GalerkinRole role,
        GalerkinCandidateList[] candidateListRef,
        GalerkinElement topElementRef,
        AxisAlignedBoundingBox topLevelBoundingBoxRef,
        int node,
        double epsilon)
    {
        /// BORROW: result of `GalerkinState.getGeometries`; valid in this method.
        final GalerkinGeometryTable geometriesRef = galerkinStateRef.getGeometries();
        final boolean bounded = geometriesRef.isBounded(node);

        // Immediately return if the node is bounded and behind the plane
        // of the patch for which interactions are created.
        if ( bounded
             && geometriesRef.getBounds(node).isBehindPlane(topElementRef.getFace().getNormal(), topElementRef.getFace().getPlaneConstant()) ) {
            return;
        }

        // If the node is bounded, do shaft culling, reducing the candidate
        // list which contains possible occluders between patch pairs.
        /// BORROW: element of `candidateListRef`; valid in this method.
        GalerkinCandidateList oldCandidateListRef = candidateListRef[0];
        if ( bounded && oldCandidateListRef != null ) {
            Shaft shaft = new Shaft(galerkinStateRef.getFaces(), geometriesRef);
            AxisAlignedBoundingBox boundingBox = geometriesRef.getBounds(node);
            shaft.constructFromBoundingBoxes(topLevelBoundingBoxRef, boundingBox, epsilon);
            shaft.setShaftOmit(topElementRef.getFaceIndex());
            /// OWN: new list used as the candidate list during this call; released before it
            /// returns.
            GalerkinCandidateList culled = new GalerkinCandidateList();
            shaft.doCulling(oldCandidateListRef, culled, galerkinStateRef.getShaftCullStrategy(), epsilon);
            candidateListRef[0] = culled;
        }

        // If the node is an aggregate, test each child node. If it is primitive,
        // create an initial link with each face it consists of.
        if ( geometriesRef.isAggregate(node) ) {
            for ( int i = 0; i < geometriesRef.getNumberOfItems(node); i++ ) {
                geometryLink(
                    galerkinStateRef,
                    role,
                    candidateListRef,
                    topElementRef,
                    topLevelBoundingBoxRef,
                    geometriesRef.getItem(node, i), epsilon);
            }
        }
        else {
            for ( int i = 0; i < geometriesRef.getNumberOfItems(node); i++ ) {
                createInitialLink(
                    galerkinStateRef,
                    role,
                    candidateListRef,
                    topElementRef,
                    topLevelBoundingBoxRef,
                    geometriesRef.getItem(node, i), epsilon);
            }
        }

        candidateListRef[0] = oldCandidateListRef;
    }

    /// BORROW: `galerkinStateRef`, `topElementRef`: valid during the call.
    public static void createInitialLinks(
        GalerkinState galerkinStateRef,
        GalerkinRole role,
        GalerkinElement topElementRef,
        double epsilon)
    {

        if ( (topElementRef.getFlags() & GalerkinElementFlags.IS_CLUSTER_MASK) != 0 ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "createInitialLinks", "cannot use this routine for cluster elements");
        }

        AxisAlignedBoundingBox topLevelBoundingBox = galerkinStateRef.getFaces().getBounds(topElementRef.getFaceIndex());

        /// BORROW: result of `GalerkinState.getClusterWorld`; valid in this method.
        GalerkinCandidateList[] candidateListRef = new GalerkinCandidateList[] {galerkinStateRef.getClusterWorld()};
        final ArrayList<Integer> sceneWorld = galerkinStateRef.getGeometries().getSceneWorld();

        for ( int i = 0; i < sceneWorld.size(); i++ ) {
            geometryLink(
                galerkinStateRef,
                role,
                candidateListRef,
                topElementRef,
                topLevelBoundingBox,
                sceneWorld.get(i), epsilon);
        }
    }
}
