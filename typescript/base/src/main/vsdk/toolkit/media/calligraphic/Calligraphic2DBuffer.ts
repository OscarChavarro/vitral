import { MediaEntity } from "../MediaEntity.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
export class Calligraphic2DBuffer extends MediaEntity {
    private lines: number[] = [];
    /**
    Creates an empty buffer. Java's `Calligraphic2DBuffer(int)` reserves room
    for a number of lines before it grows; a JavaScript array grows by itself,
    so the number is accepted and ignored.
    @param initialNumberOfLines lines the buffer holds before growing
    */
    public constructor(initialNumberOfLines?: number) {
        super();
        void initialNumberOfLines;
    }
    public init(): void {
        this.lines = [];
    }
    public add2DLine(a: Vector3Dd, b: Vector3Dd): void;
    public add2DLine(x0: number, y0: number, x1: number, y1: number): void;
    public add2DLine(a: number | Vector3Dd, b: number | Vector3Dd, c?: number, d?: number): void {
        if (a instanceof Vector3Dd) {
            this.add2DLine(a.x(), a.y(), (b as Vector3Dd).x(), (b as Vector3Dd).y());
            return;
        }
        this.lines.push(a, b as number, c!, d!, 0, 0, 0, 1);
    }
    public get2DLine(i: number): [Vector3Dd, Vector3Dd] {
        const p = i * 8;
        return [
            new Vector3Dd(this.lines[p]!, this.lines[p + 1]!, 0),
            new Vector3Dd(this.lines[p + 2]!, this.lines[p + 3]!, 0),
        ];
    }
    public getNumLines(): number {
        return this.lines.length / 8;
    }
    /**
    Adds, after the lines of this buffer, the lines of another one, in their
    order and with their values.
    @param other buffer whose lines are copied (it is not modified)
    */
    public append(other: Calligraphic2DBuffer): void {
        const n = other.lines.length;
        for (let i = 0; i < n; i++) {
            this.lines.push(other.lines[i]!);
        }
    }
}
