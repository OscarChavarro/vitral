import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { ClusterLeafOperation } from "./ClusterLeafOperation.js";

export class PowerAccumulator implements ClusterLeafOperation {
    private readonly sourceRadiance: ColorRgbMutable;
    private readonly samplePoint: Vector3Dd;
    private readonly accumulatedRadiance: ColorRgbMutable;

    public constructor(inSourceRadiance: ColorRgbMutable, inSamplePoint: Vector3Dd) {
        this.sourceRadiance = inSourceRadiance;
        this.samplePoint = inSamplePoint;
        this.accumulatedRadiance = new ColorRgbMutable();
        this.accumulatedRadiance.clear();
    }

    public getAccumulatedRadiance(): ColorRgbMutable {
        return this.accumulatedRadiance;
    }

    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call
    public apply(galerkinElementRef: GalerkinElement, galerkinStateRef: GalerkinState, epsilon: number): void {
        let dir = new Vector3Dd();
        dir = this.samplePoint.subtract(galerkinElementRef.getFace().getMidPoint());
        const dist = dir.length();
        let srcOs: number;
        if (dist < epsilon) {
            srcOs = 1.0;
        } else {
            srcOs = dir.dotProduct(galerkinElementRef.getFace().getNormal()) / dist;
        }
        if (srcOs <= 0.0) {
            return;
        }

        let rad: ColorRgbMutable;
        if (
            galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL ||
            galerkinStateRef.isJacobi()
        ) {
            rad = (galerkinElementRef.getRadiance() as ColorRgbMutable[])[0]!;
        } else {
            rad = (galerkinElementRef.getUnShotRadiance() as ColorRgbMutable[])[0]!;
        }

        this.accumulatedRadiance.addScaled(this.sourceRadiance, srcOs * galerkinElementRef.getArea(), rad);
    }
}
