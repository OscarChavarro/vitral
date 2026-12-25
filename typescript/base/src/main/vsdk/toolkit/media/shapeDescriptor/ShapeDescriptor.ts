import { MediaEntity } from "../MediaEntity.js";
export abstract class ShapeDescriptor extends MediaEntity {
    protected label: string;
    public constructor(label: string) {
        super();
        this.label = label;
    }
    public getLabel(): string {
        return this.label;
    }
    public setLabel(label: string): void {
        this.label = label;
    }
    /// OWN (return): new array, or null when there is none; the caller owns it
    public abstract getFeatureVector(): Float64Array;
    /// BORROW: `vectorRef`: valid during the call
    public abstract setFeatureVector(vectorRef: Float64Array | number[]): void;
}
