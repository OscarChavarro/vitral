import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { Interaction } from "../hierarchicalModel/Interaction.js";
import { ClusterTraversalStrategy } from "./ClusterTraversalStrategy.js";
import { ClusterLeafOperation } from "./ClusterLeafOperation.js";

export class OrientedGatherer implements ClusterLeafOperation {
    /// ARENA: link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    private readonly linkRef: Interaction;
    /// BORROW: array of the caller; valid during the cluster traversal
    private readonly sourceRadianceRef: ColorRgbMutable[];

    /// ARENA: `inLinkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`
    /// BORROW: `inSourceRadianceRef`: kept in attribute `sourceRadianceRef`
    public constructor(inLinkRef: Interaction, inSourceRadianceRef: ColorRgbMutable[]) {
        this.linkRef = inLinkRef;
        this.sourceRadianceRef = inSourceRadianceRef;
    }

    /// BORROW: `galerkinElementRef`, `_galerkinStateRef`: valid during the call
    public apply(galerkinElementRef: GalerkinElement, _galerkinStateRef: GalerkinState, epsilon: number): void {
        const areaFactor =
            ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(galerkinElementRef, epsilon) /
            (0.25 * this.linkRef.getReceiverElement().getArea());

        ClusterTraversalStrategy.isotropicGatherRadiance(
            galerkinElementRef,
            areaFactor,
            this.linkRef,
            this.sourceRadianceRef,
        );
    }
}
