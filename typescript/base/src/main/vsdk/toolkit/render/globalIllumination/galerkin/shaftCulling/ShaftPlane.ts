// The plane normal[0] x + normal[1] y + normal[2] z + constantCoefficient = 0
export class ShaftPlane {
    private normal: number[];
    private constantCoefficient: number;

    public constructor() {
        this.normal = new Array<number>(3).fill(0.0);
        this.constantCoefficient = 0.0;
    }

    /// BORROW (return): attribute `normal`
    public getNormal(): number[] {
        return this.normal;
    }

    public getConstantCoefficient(): number {
        return this.constantCoefficient;
    }

    public setConstantCoefficient(value: number): void {
        this.constantCoefficient = value;
    }
}
