import { ColorRgb } from "../../../../common/color/ColorRgb.js";
import type { GalerkinFaceTable } from "./GalerkinFaceTable.js";

/**
The radiometric summary of the faces of a solve that the solver takes as
reference: the total area of the faces, the maximum self-emitted radiance and
power of a face (the references of the refinement thresholds), and an
estimate of the average radiance of the scene (the initial and ambient
radiance). An input given by the host, either its own summary of the scene or
the one of fromFaces.

Value: immutable.
*/
export class GalerkinRadiometry {
    private readonly totalArea: number;
    private readonly maxSelfEmittedRadiance: ColorRgb;
    private readonly maxSelfEmittedPower: ColorRgb;
    private readonly estimatedAverageRadiance: ColorRgb;

    /** Without arguments, the summary of no faces: all values zero */
    public constructor();
    public constructor(
        inTotalArea: number,
        inMaxSelfEmittedRadiance: ColorRgb,
        inMaxSelfEmittedPower: ColorRgb,
        inEstimatedAverageRadiance: ColorRgb,
    );
    public constructor(
        inTotalArea: number = 0.0,
        inMaxSelfEmittedRadiance: ColorRgb = new ColorRgb(0.0, 0.0, 0.0),
        inMaxSelfEmittedPower: ColorRgb = new ColorRgb(0.0, 0.0, 0.0),
        inEstimatedAverageRadiance: ColorRgb = new ColorRgb(0.0, 0.0, 0.0),
    ) {
        this.totalArea = inTotalArea;
        this.maxSelfEmittedRadiance = inMaxSelfEmittedRadiance;
        this.maxSelfEmittedPower = inMaxSelfEmittedPower;
        this.estimatedAverageRadiance = inEstimatedAverageRadiance;
    }

    /**
    The summary of the faces of the table in a closed scene of diffuse faces
    without background radiation. The average radiance is estimated as the
    emitted power spread over the whole area, divided by the average
    absorption: (sum A Ed / (pi sum A)) / (1 - sum A rho / sum A), per channel
    */
    public static fromFaces(faces: GalerkinFaceTable): GalerkinRadiometry {
        let area = 0.0;
        const power = [0.0, 0.0, 0.0];
        const reflectivity = [0.0, 0.0, 0.0];
        let maxRadiance = new ColorRgb(0.0, 0.0, 0.0);
        let maxPower = new ColorRgb(0.0, 0.0, 0.0);
        for (let k = 0; k < faces.getNumberOfOrderedFaces(); k++) {
            const face = faces.getFaceInOrder(k);
            const faceArea = faces.getFace(face).getArea();
            const ed = faces.isLightSource(face) ? faces.getEd(face) : new ColorRgb(0.0, 0.0, 0.0);
            const rd = faces.getRd(face);
            const facePower = new ColorRgb(faceArea * ed.getR(), faceArea * ed.getG(), faceArea * ed.getB());
            area += faceArea;
            power[0]! += facePower.getR();
            power[1]! += facePower.getG();
            power[2]! += facePower.getB();
            reflectivity[0]! += faceArea * rd.getR();
            reflectivity[1]! += faceArea * rd.getG();
            reflectivity[2]! += faceArea * rd.getB();
            maxRadiance = ed.multiply(1.0 / Math.PI).maximum(maxRadiance);
            maxPower = facePower.maximum(maxPower);
        }
        if (area <= 0.0) {
            return new GalerkinRadiometry();
        }
        const averageAbsorption = new ColorRgb(
            1.0 - reflectivity[0]! / area,
            1.0 - reflectivity[1]! / area,
            1.0 - reflectivity[2]! / area,
        );
        const averageRadiance = new ColorRgb(power[0]!, power[1]!, power[2]!)
            .scaleInverse(Math.PI * area)
            .divide(averageAbsorption);
        return new GalerkinRadiometry(area, maxRadiance, maxPower, averageRadiance);
    }

    public getTotalArea(): number {
        return this.totalArea;
    }

    public getMaxSelfEmittedRadiance(): ColorRgb {
        return this.maxSelfEmittedRadiance;
    }

    public getMaxSelfEmittedPower(): ColorRgb {
        return this.maxSelfEmittedPower;
    }

    public getEstimatedAverageRadiance(): ColorRgb {
        return this.estimatedAverageRadiance;
    }
}
