import type { PolyhedralBoundedSolid } from "@vitral/base";
import { SolidParts, type SolidPart } from "./SolidParts";

/**
The head of a listener, in meters: the origin is the point between its ears, which are at `EAR_DISTANCE` in +Y (the
left one) and -Y, and it looks to +X. It is the union of a solid of revolution, with the neck, and the nose.
*/
export class HeadModel {
    public static readonly EAR_DISTANCE = 0.0875;
    /** From the ears to the top */
    public static readonly HEIGHT = 0.13;

    private constructor() {}

    public static createParts(): SolidPart[] {
        return [
            {
                name: "head",
                solid: HeadModel.createHead(),
                finish: { color: [0.62, 0.74, 0.82], shine: 0.25, phongExponent: 20.0 },
            },
        ];
    }

    private static createHead(): PolyhedralBoundedSolid {
        const skull = SolidParts.revolve([
            [-0.21, 0.0],
            [-0.21, 0.055],
            [-0.12, 0.05],
            [-0.09, 0.066],
            [-0.03, 0.08],
            [0.03, 0.082],
            [0.08, 0.068],
            [0.115, 0.036],
            [HeadModel.HEIGHT, 0.0],
        ]);
        const nose = SolidParts.place(SolidParts.frustum(0.05, 0.112, 0.024, 0.009, 8), 0.0, 0.0, -0.0213);
        return SolidParts.union(SolidParts.raise(skull, Math.PI / 2.0), nose);
    }
}
