import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";

/**
Operations over contiguous arrays of colors (Galerkin basis coefficients).
Single-color arithmetic lives in ColorRgbMutable. TypeScript: the arrays are
arrays of ColorRgbMutable (or of ColorRgbCell views of the element table),
written in place.
*/
export class ColorRgbMath {
    private constructor() {}

    /// BORROW: `destRef`, `srcRef`: valid during the call
    public static arrayCopy(destRef: ColorRgbMutable[], srcRef: ColorRgbMutable[], count: number): void {
        for (let i = 0; i < count; i++) {
            let destination = destRef[i];
            if (destination === undefined || destination === null) {
                destRef[i] = new ColorRgbMutable();
                destination = destRef[i];
            }
            const source = srcRef[i];
            if (source === undefined || source === null || destination === undefined) {
                destination?.clear();
            } else {
                destination.set(source.getRed(), source.getGreen(), source.getBlue());
            }
        }
    }

    /// BORROW: `destRef`, `srcRef`: valid during the call
    public static arrayAdd(destRef: ColorRgbMutable[], srcRef: ColorRgbMutable[], count: number): void {
        for (let i = 0; i < count; i++) {
            const destination = destRef[i];
            const source = srcRef[i];
            if (destination !== undefined && source !== undefined) {
                destination.add(destination, source);
            }
        }
    }

    /// BORROW: `destRef`: valid during the call
    public static arrayClear(destRef: ColorRgbMutable[], count: number): void {
        for (let i = 0; i < count; i++) {
            destRef[i]?.clear();
        }
    }
}
