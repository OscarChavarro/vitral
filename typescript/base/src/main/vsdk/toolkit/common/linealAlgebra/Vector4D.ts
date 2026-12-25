export class Vector4D {
    private xv: number;
    private yv: number;
    private zv: number;
    private wv: number;

    public constructor(x = 0.0, y = 0.0, z = 0.0, w = 0.0) {
        this.xv = x;
        this.yv = y;
        this.zv = z;
        this.wv = w;
    }

    public x(): number {
        return this.xv;
    }

    public setX(value: number): void {
        this.xv = value;
    }

    public y(): number {
        return this.yv;
    }

    public setY(value: number): void {
        this.yv = value;
    }

    public z(): number {
        return this.zv;
    }

    public setZ(value: number): void {
        this.zv = value;
    }

    public w(): number {
        return this.wv;
    }

    public setW(value: number): void {
        this.wv = value;
    }
}
