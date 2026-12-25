import { ShapeDescriptor } from "./ShapeDescriptor.js";
import { VSDK } from "../../common/VSDK.js";
import { Logger } from "../../common/logging/Logger.js";
export class PrimitiveCountShapeDescriptor extends ShapeDescriptor {
    /// OWN: part of this object; released with it
    private featureVector = new Float64Array(VSDK.PRIMITIVE_TYPE_COUNT);
    public setFeature(t: number, count: number | bigint): void {
        if (t < 0 || t >= this.featureVector.length) return;
        this.featureVector[t] = Number(count);
    }
    /// BORROW (return): attribute `featureVector`; valid while this descriptor lives
    public getFeatureVector(): Float64Array {
        return this.featureVector;
    }
    /// BORROW: `vRef`: valid during the call
    public setFeatureVector(vRef: Float64Array | number[]): void {
        if (vRef.length !== this.featureVector.length) {
            Logger.reportMessage(
                this,
                VSDK.ERROR,
                "setFeatureVector",
                "Trying to set featurevector from incorrectly sized data!",
            );
            return;
        }
        this.featureVector = Float64Array.from(vRef);
    }
    public override toString(): string {
        return `Primitive counts for ${this.featureVector.length} primitives:\n${Array.from(this.featureVector, (x) => `  - ${VSDK.formatDouble(x)}\n`).join("")}`;
    }
}
