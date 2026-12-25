import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { ClusterLeafOperation } from "./ClusterLeafOperation.js";

export class MaximumRadianceAccumulator implements ClusterLeafOperation {
    private accumulatedRadiance: ColorRgbMutable;

    public constructor() {
        this.accumulatedRadiance = new ColorRgbMutable();
        this.accumulatedRadiance.clear();
    }

    public getAccumulatedRadiance(): ColorRgbMutable {
        return this.accumulatedRadiance;
    }

    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call
    public apply(galerkinElementRef: GalerkinElement, galerkinStateRef: GalerkinState, _epsilon: number): void {
        let rad: ColorRgbMutable;
        if (
            galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL ||
            galerkinStateRef.isJacobi()
        ) {
            rad = (galerkinElementRef.getRadiance() as ColorRgbMutable[])[0]!;
        } else {
            rad = (galerkinElementRef.getUnShotRadiance() as ColorRgbMutable[])[0]!;
        }
        this.accumulatedRadiance.maximum(this.accumulatedRadiance, rad);
    }
}
