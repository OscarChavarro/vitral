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
    private static void createInitialLink(
        GalerkinState galerkinState,
        GalerkinRole role,
        GalerkinCandidateList[] candidateList,
        GalerkinElement topElement,
        AxisAlignedBoundingBox topLevelBoundingBox,
        int face,
        double epsilon)
    {
        final GalerkinFaceTable faces = galerkinState.getFaces();
        if ( !faces.getFace(face).facing(topElement.getFace()) ) {
            return;
        }

        GalerkinElement receiverElement = null;
        GalerkinElement sourceElement = null;
        GalerkinElement topLevelElement = GalerkinElement.fromFaceIndex(galerkinState, face);

        switch ( role ) {
            case SOURCE:
                receiverElement = topLevelElement;
                sourceElement = topElement;
                break;
            case RECEIVER:
                receiverElement = topElement;
                sourceElement = topLevelElement;
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "createInitialLink", "Impossible element role");
        }

        GalerkinCandidateList oldCandidateList = candidateList[0];
        if ( (galerkinState.getExactVisibility() != 0
              || galerkinState.getShaftCullMode() == GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING)
             && oldCandidateList != null ) {
            Shaft shaft = new Shaft(faces, galerkinState.getGeometries());

            if ( galerkinState.getExactVisibility() != 0 ) {
                if ( receiverElement != null && sourceElement != null ) {
                    ShaftPolygon receiverPolygon = new ShaftPolygon();
                    ShaftPolygon sourcePolygon = new ShaftPolygon();
                    receiverElement.initPolygon(receiverPolygon);
                    sourceElement.initPolygon(sourcePolygon);
                    shaft.constructFromPolygonToPolygon(receiverPolygon, sourcePolygon, epsilon);
                }
            }
            else {
                AxisAlignedBoundingBox boundingBox = faces.getBounds(face);
                shaft.constructFromBoundingBoxes(topLevelBoundingBox, boundingBox, epsilon);
            }

            shaft.setShaftOmit(topElement.getFaceIndex());
            shaft.setShaftOmit(face);
            GalerkinCandidateList culled = new GalerkinCandidateList();
            shaft.doCulling(oldCandidateList, culled, galerkinState.getShaftCullStrategy(), epsilon);
            candidateList[0] = culled;

            if ( shaft.isCut() ) {
                // One face causes full occlusion
                candidateList[0] = oldCandidateList;
                return;
            }
        }

        Interaction link = Interaction.createWork(galerkinState);
        link.setReceiverElement(receiverElement);
        link.setSourceElement(sourceElement);

        if ( receiverElement != null ) {
            link.setNumberOfBasisFunctionsOnReceiver(receiverElement.getBasisSize());
        }

        if ( sourceElement != null ) {
            link.setNumberOfBasisFunctionsOnSource(sourceElement.getBasisSize());
        }

        boolean isSceneGeometry = candidateList[0] == galerkinState.getSceneWorld();
        boolean isClusteredGeometry = candidateList[0] == galerkinState.getClusterWorld();
        GalerkinCandidateList geometryListReferences = candidateList[0];
        FormFactorStrategy.computeAreaToAreaFormFactorVisibility(
            galerkinState.getVisibilityWorkspace(),
            galerkinState.getFormFactorWorkspace(),
            geometryListReferences,
            isSceneGeometry,
            isClusteredGeometry,
            link,
            galerkinState, epsilon);

        if ( galerkinState.getExactVisibility() != 0
             || galerkinState.getShaftCullMode() == GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING ) {
            candidateList[0] = oldCandidateList;
        }

        if ( (link.getVisibility() & 0xFF) > 0 ) {
            Interaction newLink = Interaction.interactionDuplicate(link);

            // Store interactions with the source patch for the progressive radiosity
            // method and with the receiving patch for gathering methods.
            if ( galerkinState.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
                if ( sourceElement != null ) {
                    sourceElement.addInteraction(newLink);
                }
            }
            else if ( receiverElement != null ) {
                receiverElement.addInteraction(newLink);
            }
        }

        Interaction.releaseWork(link);
    }

    private static void geometryLink(
        GalerkinState galerkinState,
        GalerkinRole role,
        GalerkinCandidateList[] candidateList,
        GalerkinElement topElement,
        AxisAlignedBoundingBox topLevelBoundingBox,
        int node,
        double epsilon)
    {
        final GalerkinGeometryTable geometries = galerkinState.getGeometries();
        final boolean bounded = geometries.isBounded(node);

        // Immediately return if the node is bounded and behind the plane
        // of the patch for which interactions are created.
        if ( bounded
             && geometries.getBounds(node).isBehindPlane(topElement.getFace().getNormal(), topElement.getFace().getPlaneConstant()) ) {
            return;
        }

        // If the node is bounded, do shaft culling, reducing the candidate
        // list which contains possible occluders between patch pairs.
        GalerkinCandidateList oldCandidateList = candidateList[0];
        if ( bounded && oldCandidateList != null ) {
            Shaft shaft = new Shaft(galerkinState.getFaces(), geometries);
            AxisAlignedBoundingBox boundingBox = geometries.getBounds(node);
            shaft.constructFromBoundingBoxes(topLevelBoundingBox, boundingBox, epsilon);
            shaft.setShaftOmit(topElement.getFaceIndex());
            GalerkinCandidateList culled = new GalerkinCandidateList();
            shaft.doCulling(oldCandidateList, culled, galerkinState.getShaftCullStrategy(), epsilon);
            candidateList[0] = culled;
        }

        // If the node is an aggregate, test each child node. If it is primitive,
        // create an initial link with each face it consists of.
        if ( geometries.isAggregate(node) ) {
            for ( int i = 0; i < geometries.getNumberOfItems(node); i++ ) {
                geometryLink(
                    galerkinState,
                    role,
                    candidateList,
                    topElement,
                    topLevelBoundingBox,
                    geometries.getItem(node, i), epsilon);
            }
        }
        else {
            for ( int i = 0; i < geometries.getNumberOfItems(node); i++ ) {
                createInitialLink(
                    galerkinState,
                    role,
                    candidateList,
                    topElement,
                    topLevelBoundingBox,
                    geometries.getItem(node, i), epsilon);
            }
        }

        candidateList[0] = oldCandidateList;
    }

    public static void createInitialLinks(
        GalerkinState galerkinState,
        GalerkinRole role,
        GalerkinElement topElement,
        double epsilon)
    {

        if ( (topElement.getFlags() & GalerkinElementFlags.IS_CLUSTER_MASK) != 0 ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "createInitialLinks", "cannot use this routine for cluster elements");
        }

        AxisAlignedBoundingBox topLevelBoundingBox = galerkinState.getFaces().getBounds(topElement.getFaceIndex());

        GalerkinCandidateList[] candidateList = new GalerkinCandidateList[] {galerkinState.getClusterWorld()};
        final ArrayList<Integer> sceneWorld = galerkinState.getGeometries().getSceneWorld();

        for ( int i = 0; i < sceneWorld.size(); i++ ) {
            geometryLink(
                galerkinState,
                role,
                candidateList,
                topElement,
                topLevelBoundingBox,
                sceneWorld.get(i), epsilon);
        }
    }
}
