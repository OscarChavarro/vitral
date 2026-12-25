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
    /// BORROW: `galerkinStateRef`, `candidateListRef`, `topElementRef`: valid during the call
    /// BORROW: `topLevelBoundingBoxRef`: kept in attribute `referenceItem1Ref`
    private static createInitialLink(
        galerkinStateRef: GalerkinState,
        role: GalerkinRole,
        candidateListRef: Array<GalerkinCandidateList | null>,
        topElementRef: GalerkinElement,
        topLevelBoundingBoxRef: AxisAlignedBoundingBox,
        face: number,
        epsilon: number,
    ): void {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this function
        const facesRef = galerkinStateRef.getFaces()!;
        if (!facesRef.getFace(face).facing(topElementRef.getFace())) {
            return;
        }

        /// BORROW: `topLevelElementRef`, parameter `topElementRef`; valid in this function
        let receiverElementRef: GalerkinElement;
        /// BORROW: parameter `topElementRef`, `topLevelElementRef`; valid in this function
        let sourceElementRef: GalerkinElement;
        /// BORROW: result of `GalerkinElement.fromFaceIndex`; valid in this function
        const topLevelElementRef = GalerkinElement.fromFaceIndex(galerkinStateRef, face);

        switch (role) {
            case GalerkinRole.SOURCE:
                receiverElementRef = topLevelElementRef;
                sourceElementRef = topElementRef;
                break;
            case GalerkinRole.RECEIVER:
                receiverElementRef = topElementRef;
                sourceElementRef = topLevelElementRef;
                break;
            default:
                VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "createInitialLink", "Impossible element role");
                return;
        }

        /// BORROW: element of `candidateListRef`; valid in this function
        const oldCandidateListRef = candidateListRef[0];
        if (
            (galerkinStateRef.getExactVisibility() !== 0 ||
                galerkinStateRef.getShaftCullMode() === GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING) &&
            oldCandidateListRef !== null
        ) {
            const shaft = new Shaft(facesRef, galerkinStateRef.getGeometries()!);

            if (galerkinStateRef.getExactVisibility() !== 0) {
                /// OWN: released at the end of this function
                const receiverPolygon = new ShaftPolygon();
                /// OWN: released at the end of this function
                const sourcePolygon = new ShaftPolygon();
                receiverElementRef.initPolygon(receiverPolygon);
                sourceElementRef.initPolygon(sourcePolygon);
                shaft.constructFromPolygonToPolygon(receiverPolygon, sourcePolygon, epsilon);
            } else {
                const boundingBox = facesRef.getBounds(face);
                shaft.constructFromBoundingBoxes(topLevelBoundingBoxRef, boundingBox, epsilon);
            }

            shaft.setShaftOmit(topElementRef.getFaceIndex());
            shaft.setShaftOmit(face);
            /// OWN: new list used as the candidate list during this call; released before it returns
            const culled = new GalerkinCandidateList();
            shaft.doCulling(oldCandidateListRef ?? null, culled, galerkinStateRef.getShaftCullStrategy(), epsilon);
            candidateListRef[0] = culled;

            if (shaft.isCut()) {
                // One face causes full occlusion
                candidateListRef[0] = oldCandidateListRef ?? null;
                return;
            }
        }

        /// BORROW: result of `Interaction.createWork`; valid in this function
        const linkRef = Interaction.createWork(galerkinStateRef);
        linkRef.setReceiverElement(receiverElementRef);
        linkRef.setSourceElement(sourceElementRef);

        linkRef.setNumberOfBasisFunctionsOnReceiver(receiverElementRef.getBasisSize());
        linkRef.setNumberOfBasisFunctionsOnSource(sourceElementRef.getBasisSize());

        const isSceneGeometry = candidateListRef[0] === galerkinStateRef.getSceneWorld();
        const isClusteredGeometry = candidateListRef[0] === galerkinStateRef.getClusterWorld();
        /// BORROW: element of `candidateListRef`; valid in this function
        const geometryListReferencesRef = candidateListRef[0];
        FormFactorStrategy.computeAreaToAreaFormFactorVisibility(
            galerkinStateRef.getVisibilityWorkspace(),
            galerkinStateRef.getFormFactorWorkspace(),
            geometryListReferencesRef ?? null,
            isSceneGeometry,
            isClusteredGeometry,
            linkRef,
            galerkinStateRef,
            epsilon,
        );

        if (
            galerkinStateRef.getExactVisibility() !== 0 ||
            galerkinStateRef.getShaftCullMode() === GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING
        ) {
            candidateListRef[0] = oldCandidateListRef ?? null;
        }

        if ((linkRef.getVisibility() & 0xff) > 0) {
            /// BORROW: result of `Interaction.interactionDuplicate`; valid in this function
            const newLinkRef = Interaction.interactionDuplicate(linkRef);
            if (galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
                sourceElementRef.addInteraction(newLinkRef);
            } else {
                receiverElementRef.addInteraction(newLinkRef);
            }
        }
        Interaction.releaseWork(linkRef);
    }

    /// BORROW: `galerkinStateRef`, `candidateListRef`, `topElementRef`: valid during the call
    /// BORROW: `topLevelBoundingBoxRef`: kept in attribute `referenceItem1Ref`
    private static geometryLink(
        galerkinStateRef: GalerkinState,
        role: GalerkinRole,
        candidateListRef: Array<GalerkinCandidateList | null>,
        topElementRef: GalerkinElement,
        topLevelBoundingBoxRef: AxisAlignedBoundingBox,
        node: number,
        epsilon: number,
    ): void {
        /// BORROW: result of `GalerkinState.getGeometries`; valid in this function
        const geometriesRef = galerkinStateRef.getGeometries()!;
        const bounded = geometriesRef.isBounded(node);

        // Immediately return if the node is bounded and behind the plane of the patch for which interactions are created
        if (
            bounded &&
            geometriesRef
                .getBounds(node)
                .isBehindPlane(topElementRef.getFace().getNormal(), topElementRef.getFace().getPlaneConstant())
        ) {
            return;
        }

        // If the node is bounded, do shaft culling, reducing the candidate list
        // which contains the possible occluder between a pair of patches for which
        // an initial link will need to be created
        /// BORROW: element of `candidateListRef`; valid in this function
        const oldCandidateListRef = candidateListRef[0] ?? null;
        if (bounded && oldCandidateListRef !== null) {
            const shaft = new Shaft(galerkinStateRef.getFaces()!, geometriesRef);
            const boundingBox = geometriesRef.getBounds(node);
            shaft.constructFromBoundingBoxes(topLevelBoundingBoxRef, boundingBox, epsilon);
            shaft.setShaftOmit(topElementRef.getFaceIndex());
            /// OWN: new list used as the candidate list during this call; released before it returns
            const culled = new GalerkinCandidateList();
            shaft.doCulling(oldCandidateListRef, culled, galerkinStateRef.getShaftCullStrategy(), epsilon);
            candidateListRef[0] = culled;
        }

        // If the node is an aggregate, test each of its children nodes, if it
        // is a primitive, create an initial link with each face it consists of
        if (geometriesRef.isAggregate(node)) {
            for (let i = 0; i < geometriesRef.getNumberOfItems(node); i++) {
                LinkingSimpleStrategy.geometryLink(
                    galerkinStateRef,
                    role,
                    candidateListRef,
                    topElementRef,
                    topLevelBoundingBoxRef,
                    geometriesRef.getItem(node, i),
                    epsilon,
                );
            }
        } else {
            for (let i = 0; i < geometriesRef.getNumberOfItems(node); i++) {
                LinkingSimpleStrategy.createInitialLink(
                    galerkinStateRef,
                    role,
                    candidateListRef,
                    topElementRef,
                    topLevelBoundingBoxRef,
                    geometriesRef.getItem(node, i),
                    epsilon,
                );
            }
        }

        candidateListRef[0] = oldCandidateListRef;
    }

    /// BORROW: `galerkinStateRef`, `topElementRef`: valid during the call
    public static createInitialLinks(
        galerkinStateRef: GalerkinState,
        role: GalerkinRole,
        topElementRef: GalerkinElement,
        epsilon: number,
    ): void {
        if ((topElementRef.getFlags() & GalerkinElementFlags.IS_CLUSTER_MASK) !== 0) {
            VsdkLogger.reportMessage(
                "LinkingSimpleStrategy",
                VsdkLogger.FATAL_ERROR,
                "createInitialLinks",
                "cannot use this routine for cluster elements",
            );
            return;
        }

        const topLevelBoundingBox = galerkinStateRef.getFaces()!.getBounds(topElementRef.getFaceIndex());

        /// BORROW: result of `GalerkinState.getClusterWorld`; valid in this function
        const candidateListRef: Array<GalerkinCandidateList | null> = [galerkinStateRef.getClusterWorld()];
        const sceneWorld = galerkinStateRef.getGeometries()!.getSceneWorld();

        for (let i = 0; i < sceneWorld.length; i++) {
            LinkingSimpleStrategy.geometryLink(
                galerkinStateRef,
                role,
                candidateListRef,
                topElementRef,
                topLevelBoundingBox,
                sceneWorld[i]!,
                epsilon,
            );
        }
    }
}
