import { ColorRgb } from "./ColorRgb.js";

/**
Port of `vsdk.toolkit.common.color.PastelColors`.

Pastel colors that tell apart the elements of a list: the hue of each one is
the one of the element before turned by the golden angle, so that near
elements never look alike, however many there are.
*/
export class PastelColors {
    private static readonly GOLDEN_ANGLE = 137.508;
    private static readonly SATURATION = 0.65;
    private static readonly LIGHTNESS = 0.75;

    private constructor() {}

    /**
    The color of the element in a place of a list, from 0
    @param firstHue the hue of the first one, in degrees: 0 is red
    */
    public static colorOf(firstHue: number, order: number): ColorRgb {
        const hue = ((firstHue + order * PastelColors.GOLDEN_ANGLE) % 360.0) / 360.0;
        const q = PastelColors.LIGHTNESS + PastelColors.SATURATION - PastelColors.LIGHTNESS * PastelColors.SATURATION;
        const p = 2.0 * PastelColors.LIGHTNESS - q;
        return new ColorRgb(
            PastelColors.channel(p, q, hue + 1.0 / 3.0),
            PastelColors.channel(p, q, hue),
            PastelColors.channel(p, q, hue - 1.0 / 3.0),
        );
    }

    private static channel(p: number, q: number, hue: number): number {
        let t = hue;
        if (t < 0.0) {
            t += 1.0;
        }
        if (t > 1.0) {
            t -= 1.0;
        }
        if (t < 1.0 / 6.0) {
            return p + (q - p) * 6.0 * t;
        }
        if (t < 1.0 / 2.0) {
            return q;
        }
        if (t < 2.0 / 3.0) {
            return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
        }
        return p;
    }
}
