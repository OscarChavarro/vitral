// The plane normal[0] x + normal[1] y + normal[2] z + constantCoefficient = 0
export class ShaftPlane {
    public normal: number[];
    public constantCoefficient: number;

    public constructor() {
        this.normal = new Array<number>(3).fill(0.0);
        this.constantCoefficient = 0.0;
    }
}
