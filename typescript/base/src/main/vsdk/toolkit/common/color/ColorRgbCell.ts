import { ColorRgbMutable } from "./ColorRgbMutable.js";

/**
A ColorRgbMutable whose three components are cells of a Float64Array
column (red, green and blue at offset, offset + 1 and offset + 2): every
ColorRgbMutable operation on it reads and writes the column, so code written
for colour objects works unchanged on the flat colour columns of the Galerkin
element table (step 11 of `doc/typeScriptSharedMemoryAllocationPlan.md`).
The arithmetic is that of ColorRgbMutable (inherited), on the same doubles:
a Float64Array cell holds a number exactly.

The components are accessors on the prototype (defined below, not as class
accessors, because TypeScript does not let an accessor override the declared
fields of ColorRgbMutable). Views are meant to be made once and kept (one per
coefficient of a handle), not made per access.
*/
export class ColorRgbCell extends ColorRgbMutable {
    /// BORROW: column of the table of the caller; must outlive this view of it
    private readonly cellsRef: Float64Array;
    private readonly offset: number;

    public constructor(inCells: Float64Array, inOffset: number) {
        super(ColorRgbMutable.NO_COMPONENTS);
        this.cellsRef = inCells;
        this.offset = inOffset;
    }

    public getCells(): Float64Array {
        return this.cellsRef;
    }

    public getOffset(): number {
        return this.offset;
    }

    static {
        Object.defineProperties(ColorRgbCell.prototype, {
            red: {
                get(this: ColorRgbCell): number {
                    return this.cellsRef[this.offset]!;
                },
                set(this: ColorRgbCell, value: number): void {
                    this.cellsRef[this.offset] = value;
                },
                configurable: true,
                enumerable: true,
            },
            green: {
                get(this: ColorRgbCell): number {
                    return this.cellsRef[this.offset + 1]!;
                },
                set(this: ColorRgbCell, value: number): void {
                    this.cellsRef[this.offset + 1] = value;
                },
                configurable: true,
                enumerable: true,
            },
            blue: {
                get(this: ColorRgbCell): number {
                    return this.cellsRef[this.offset + 2]!;
                },
                set(this: ColorRgbCell, value: number): void {
                    this.cellsRef[this.offset + 2] = value;
                },
                configurable: true,
                enumerable: true,
            },
        });
    }
}
