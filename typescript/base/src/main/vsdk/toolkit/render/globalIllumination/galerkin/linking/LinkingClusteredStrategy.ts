import { GalerkinBasis } from "../hierarchicalModel/GalerkinBasis.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinRole } from "../hierarchicalModel/GalerkinRole.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { Interaction } from "../hierarchicalModel/Interaction.js";
import { Double } from "../../../../../../java/lang/Double.js";

export class LinkingClusteredStrategy {
    /// BORROW: `elementRef`, `galerkinStateRef`: valid during the call
    public static createInitialLinks(
        elementRef: GalerkinElement,
        role: GalerkinRole,
        galerkinStateRef: GalerkinState,
    ): void {
        /// BORROW: parameter `elementRef`, result of `GalerkinState.getTopCluster`; valid in this function
        let receiverElementRef: GalerkinElement | null;
        /// BORROW: result of `GalerkinState.getTopCluster`, parameter `elementRef`; valid in this function
        let sourceElementRef: GalerkinElement | null;

        switch (role) {
            case GalerkinRole.RECEIVER:
                receiverElementRef = elementRef;
                sourceElementRef = galerkinStateRef.getTopCluster();
                break;
            case GalerkinRole.SOURCE:
                sourceElementRef = elementRef;
                receiverElementRef = galerkinStateRef.getTopCluster();
                break;
            default:
                return;
        }

        if (receiverElementRef === null || sourceElementRef === null) {
            return;
        }

        let n = receiverElementRef.getBasisSize() * sourceElementRef.getBasisSize();
        const K = new Array<number>(GalerkinBasis.MAX_BASIS_SIZE * GalerkinBasis.MAX_BASIS_SIZE).fill(0.0);
        if (n <= 0) {
            n = 1;
        }
        for (let i = 0; i < n; i++) {
            K[i] = 0.0;
        }

        /// BORROW: result of `Interaction.create`; valid in this function
        const newLinkRef = Interaction.create(
            galerkinStateRef,
            receiverElementRef,
            sourceElementRef,
            K,
            Double.MAX_VALUE, // Huge value error on the form factor
            receiverElementRef.getBasisSize(),
            sourceElementRef.getBasisSize(),
            1,
            128,
        );

        if (galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
            sourceElementRef.addInteraction(newLinkRef);
        } else {
            receiverElementRef.addInteraction(newLinkRef);
        }
    }
}
