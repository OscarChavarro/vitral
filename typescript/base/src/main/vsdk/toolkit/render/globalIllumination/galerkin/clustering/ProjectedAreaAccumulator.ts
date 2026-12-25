import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { ClusterTraversalStrategy } from "./ClusterTraversalStrategy.js";
import { ClusterLeafOperation } from "./ClusterLeafOperation.js";

export class ProjectedAreaAccumulator implements ClusterLeafOperation {
    private totalProjectedArea: number;

    public constructor() {
        this.totalProjectedArea = 0.0;
    }

    /// BORROW: `galerkinElementRef`, `_galerkinStateRef`: valid during the call
    public apply(galerkinElementRef: GalerkinElement, _galerkinStateRef: GalerkinState, epsilon: number): void {
        this.totalProjectedArea += ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(
            galerkinElementRef,
            epsilon,
        );
    }

    public getTotalProjectedArea(): number {
        return this.totalProjectedArea;
    }
}
