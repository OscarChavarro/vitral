import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { ClusterTraversalStrategy } from "./ClusterTraversalStrategy.js";
import { ClusterLeafOperation } from "./ClusterLeafOperation.js";

export class ProjectedAreaAccumulator implements ClusterLeafOperation {
    private totalProjectedArea: number;

    public constructor() {
        this.totalProjectedArea = 0.0;
    }

    public apply(galerkinElement: GalerkinElement, _galerkinState: GalerkinState, epsilon: number): void {
        this.totalProjectedArea += ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(galerkinElement, epsilon);
    }

    public getTotalProjectedArea(): number {
        return this.totalProjectedArea;
    }
}
