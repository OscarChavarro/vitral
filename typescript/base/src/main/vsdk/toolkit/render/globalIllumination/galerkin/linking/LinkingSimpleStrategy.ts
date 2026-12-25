import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinRole } from "../hierarchicalModel/GalerkinRole.js";
import { GalerkinShaftCullMode } from "../shaftCulling/GalerkinShaftCullMode.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { Interaction } from "../hierarchicalModel/Interaction.js";
import { Shaft } from "../shaftCulling/Shaft.js";
import { GalerkinCandidateList } from "../shaftCulling/GalerkinCandidateList.js";
import { ShaftPolygon } from "../shaftCulling/ShaftPolygon.js";
import type { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { GalerkinElementFlags } from "../hierarchicalModel/GalerkinElementFlags.js";
import { FormFactorStrategy } from "../formFactors/FormFactorStrategy.js";

export class LinkingSimpleStrategy {
    private static createInitialLink(
        galerkinState: GalerkinState,
        role: GalerkinRole,
        candidateList: Array<GalerkinCandidateList | null>,
        topElement: GalerkinElement,
        topLevelBoundingBox: AxisAlignedBoundingBox,
        face: number,
        epsilon: number,
    ): void {
        const faces = galerkinState.getFaces()!;
        if (!faces.getFace(face).facing(topElement.getFace())) {
            return;
        }

        let receiverElement: GalerkinElement;
        let sourceElement: GalerkinElement;
        const topLevelElement = GalerkinElement.fromFaceIndex(galerkinState, face);

        switch (role) {
            case GalerkinRole.SOURCE:
                receiverElement = topLevelElement;
                sourceElement = topElement;
                break;
            case GalerkinRole.RECEIVER:
                receiverElement = topElement;
                sourceElement = topLevelElement;
                break;
            default:
                VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "createInitialLink", "Impossible element role");
                return;
        }

        const oldCandidateList = candidateList[0];
        if (
            (galerkinState.getExactVisibility() !== 0 ||
                galerkinState.getShaftCullMode() === GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING) &&
            oldCandidateList !== null
        ) {
            const shaft = new Shaft(faces, galerkinState.getGeometries()!);

            if (galerkinState.getExactVisibility() !== 0) {
                const receiverPolygon = new ShaftPolygon();
                const sourcePolygon = new ShaftPolygon();
                receiverElement.initPolygon(receiverPolygon);
                sourceElement.initPolygon(sourcePolygon);
                shaft.constructFromPolygonToPolygon(receiverPolygon, sourcePolygon, epsilon);
            } else {
                const boundingBox = faces.getBounds(face);
                shaft.constructFromBoundingBoxes(topLevelBoundingBox, boundingBox, epsilon);
            }

            shaft.setShaftOmit(topElement.getFaceIndex());
            shaft.setShaftOmit(face);
            const culled = new GalerkinCandidateList();
            shaft.doCulling(oldCandidateList ?? null, culled, galerkinState.getShaftCullStrategy(), epsilon);
            candidateList[0] = culled;

            if (shaft.isCut()) {
                // One face causes full occlusion
                candidateList[0] = oldCandidateList ?? null;
                return;
            }
        }

        const link = Interaction.createWork(galerkinState);
        link.setReceiverElement(receiverElement);
        link.setSourceElement(sourceElement);

        link.setNumberOfBasisFunctionsOnReceiver(receiverElement.getBasisSize());
        link.setNumberOfBasisFunctionsOnSource(sourceElement.getBasisSize());

        const isSceneGeometry = candidateList[0] === galerkinState.getSceneWorld();
        const isClusteredGeometry = candidateList[0] === galerkinState.getClusterWorld();
        const geometryListReferences = candidateList[0];
        FormFactorStrategy.computeAreaToAreaFormFactorVisibility(
            galerkinState.getVisibilityWorkspace(),
            galerkinState.getFormFactorWorkspace(),
            geometryListReferences ?? null,
            isSceneGeometry,
            isClusteredGeometry,
            link,
            galerkinState,
            epsilon,
        );

        if (
            galerkinState.getExactVisibility() !== 0 ||
            galerkinState.getShaftCullMode() === GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING
        ) {
            candidateList[0] = oldCandidateList ?? null;
        }

        if ((link.getVisibility() & 0xff) > 0) {
            const newLink = Interaction.interactionDuplicate(link);
            if (galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
                sourceElement.addInteraction(newLink);
            } else {
                receiverElement.addInteraction(newLink);
            }
        }
        Interaction.releaseWork(link);
    }

    private static geometryLink(
        galerkinState: GalerkinState,
        role: GalerkinRole,
        candidateList: Array<GalerkinCandidateList | null>,
        topElement: GalerkinElement,
        topLevelBoundingBox: AxisAlignedBoundingBox,
        node: number,
        epsilon: number,
    ): void {
        const geometries = galerkinState.getGeometries()!;
        const bounded = geometries.isBounded(node);

        // Immediately return if the node is bounded and behind the plane of the patch for which interactions are created
        if (
            bounded &&
            geometries
                .getBounds(node)
                .isBehindPlane(topElement.getFace().getNormal(), topElement.getFace().getPlaneConstant())
        ) {
            return;
        }

        // If the node is bounded, do shaft culling, reducing the candidate list
        // which contains the possible occluder between a pair of patches for which
        // an initial link will need to be created
        const oldCandidateList = candidateList[0] ?? null;
        if (bounded && oldCandidateList !== null) {
            const shaft = new Shaft(galerkinState.getFaces()!, geometries);
            const boundingBox = geometries.getBounds(node);
            shaft.constructFromBoundingBoxes(topLevelBoundingBox, boundingBox, epsilon);
            shaft.setShaftOmit(topElement.getFaceIndex());
            const culled = new GalerkinCandidateList();
            shaft.doCulling(oldCandidateList, culled, galerkinState.getShaftCullStrategy(), epsilon);
            candidateList[0] = culled;
        }

        // If the node is an aggregate, test each of its children nodes, if it
        // is a primitive, create an initial link with each face it consists of
        if (geometries.isAggregate(node)) {
            for (let i = 0; i < geometries.getNumberOfItems(node); i++) {
                LinkingSimpleStrategy.geometryLink(
                    galerkinState,
                    role,
                    candidateList,
                    topElement,
                    topLevelBoundingBox,
                    geometries.getItem(node, i),
                    epsilon,
                );
            }
        } else {
            for (let i = 0; i < geometries.getNumberOfItems(node); i++) {
                LinkingSimpleStrategy.createInitialLink(
                    galerkinState,
                    role,
                    candidateList,
                    topElement,
                    topLevelBoundingBox,
                    geometries.getItem(node, i),
                    epsilon,
                );
            }
        }

        candidateList[0] = oldCandidateList;
    }

    public static createInitialLinks(
        galerkinState: GalerkinState,
        role: GalerkinRole,
        topElement: GalerkinElement,
        epsilon: number,
    ): void {
        if ((topElement.getFlags() & GalerkinElementFlags.IS_CLUSTER_MASK) !== 0) {
            VsdkLogger.reportMessage(
                "LinkingSimpleStrategy",
                VsdkLogger.FATAL_ERROR,
                "createInitialLinks",
                "cannot use this routine for cluster elements",
            );
            return;
        }

        const topLevelBoundingBox = galerkinState.getFaces()!.getBounds(topElement.getFaceIndex());

        const candidateList: Array<GalerkinCandidateList | null> = [galerkinState.getClusterWorld()];
        const sceneWorld = galerkinState.getGeometries()!.getSceneWorld();

        for (let i = 0; i < sceneWorld.length; i++) {
            LinkingSimpleStrategy.geometryLink(
                galerkinState,
                role,
                candidateList,
                topElement,
                topLevelBoundingBox,
                sceneWorld[i]!,
                epsilon,
            );
        }
    }
}
