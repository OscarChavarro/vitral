import type { Reflectance } from "./InteriorTypes";

/** The colors of the lights, which the backend has as quantities of light and the page shows and asks as `#rrggbb` */
export class LightColor {
    private static readonly GAMMA = 2.2;

    private constructor() {}

    /** What the screen shows for a quantity of light from 0 to 1 */
    public static toScreen(value: number): number {
        return Math.pow(Math.max(value, 0.0), 1.0 / LightColor.GAMMA);
    }

    public static toHex({ red, green, blue }: Reflectance): string {
        const digits = [red, green, blue].map((value) =>
            Math.round(255.0 * Math.min(LightColor.toScreen(value), 1.0))
                .toString(16)
                .padStart(2, "0"),
        );
        return "#" + digits.join("");
    }

    public static fromHex(text: string): Reflectance {
        const [red, green, blue] = [1, 3, 5].map((start) =>
            Number(Math.pow(parseInt(text.substring(start, start + 2), 16) / 255.0, LightColor.GAMMA).toFixed(4)),
        );
        return { red, green, blue };
    }
}
