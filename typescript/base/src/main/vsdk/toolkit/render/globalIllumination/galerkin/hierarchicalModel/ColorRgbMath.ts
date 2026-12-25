import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";

/**
Operations over contiguous arrays of colors (Galerkin basis coefficients).
Single-color arithmetic lives in ColorRgbMutable. TypeScript: the arrays are
arrays of ColorRgbMutable (or of ColorRgbCell views of the element table),
written in place.
*/
export class ColorRgbMath {
    private constructor() {}

    public static arrayCopy(dest: ColorRgbMutable[], src: ColorRgbMutable[], count: number): void {
        for (let i = 0; i < count; i++) {
            let destination = dest[i];
            if (destination === undefined || destination === null) {
                dest[i] = new ColorRgbMutable();
                destination = dest[i];
            }
            const source = src[i];
            if (source === undefined || source === null || destination === undefined) {
                destination?.clear();
            } else {
                destination.set(source.getRed(), source.getGreen(), source.getBlue());
            }
        }
    }

    public static arrayAdd(dest: ColorRgbMutable[], src: ColorRgbMutable[], count: number): void {
        for (let i = 0; i < count; i++) {
            const destination = dest[i];
            const source = src[i];
            if (destination !== undefined && source !== undefined) {
                destination.add(destination, source);
            }
        }
    }

    public static arrayClear(dest: ColorRgbMutable[], count: number): void {
        for (let i = 0; i < count; i++) {
            dest[i]?.clear();
        }
    }
}
