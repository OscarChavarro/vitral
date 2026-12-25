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

    public apply(galerkinElement: GalerkinElement, galerkinState: GalerkinState, _epsilon: number): void {
        let rad: ColorRgbMutable;
        if (
            galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL ||
            galerkinState.isJacobi()
        ) {
            rad = (galerkinElement.getRadiance() as ColorRgbMutable[])[0]!;
        } else {
            rad = (galerkinElement.getUnShotRadiance() as ColorRgbMutable[])[0]!;
        }
        this.accumulatedRadiance.maximum(this.accumulatedRadiance, rad);
    }
}
