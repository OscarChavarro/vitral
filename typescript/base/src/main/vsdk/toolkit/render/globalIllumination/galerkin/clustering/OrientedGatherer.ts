import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { Interaction } from "../hierarchicalModel/Interaction.js";
import { ClusterTraversalStrategy } from "./ClusterTraversalStrategy.js";
import { ClusterLeafOperation } from "./ClusterLeafOperation.js";

export class OrientedGatherer implements ClusterLeafOperation {
    private readonly link: Interaction;
    private readonly sourceRadiance: ColorRgbMutable[];

    public constructor(inLink: Interaction, inSourceRadiance: ColorRgbMutable[]) {
        this.link = inLink;
        this.sourceRadiance = inSourceRadiance;
    }

    public apply(galerkinElement: GalerkinElement, _galerkinState: GalerkinState, epsilon: number): void {
        const areaFactor =
            ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(galerkinElement, epsilon) /
            (0.25 * this.link.getReceiverElement().getArea());

        ClusterTraversalStrategy.isotropicGatherRadiance(galerkinElement, areaFactor, this.link, this.sourceRadiance);
    }
}
