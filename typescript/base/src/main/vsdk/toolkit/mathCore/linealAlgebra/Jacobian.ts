export class Jacobian {
    private A: number;
    private B: number;
    private C: number;

    public constructor(inA: number, inB: number, inC: number) {
        this.A = inA;
        this.B = inB;
        this.C = inC;
    }

    public getA(): number {
        return this.A;
    }

    public getB(): number {
        return this.B;
    }

    public getC(): number {
        return this.C;
    }
}
