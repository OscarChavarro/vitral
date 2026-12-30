import { SolidParts, type SolidPart } from "./SolidParts";

/**
A microphone of the virtual world, in meters: a capsule without a stand. The origin is the point where the sound
arrives, in the middle of its grille, and it looks to +X. The grille is a sphere less a cylinder.
*/
export class VirtualMicrophoneModel {
    public static readonly RADIUS = 0.024;

    private constructor() {}

    public static createParts(): SolidPart[] {
        const radius = VirtualMicrophoneModel.RADIUS;
        const grille = SolidParts.subtract(
            SolidParts.sphere(0.0, radius),
            SolidParts.cylinder(-2.0 * radius, -0.55 * radius, 1.5 * radius),
        );
        return [
            { name: "grille", solid: grille, finish: { color: [0.85, 0.9, 0.95], shine: 0.5, phongExponent: 15.0 } },
            {
                name: "body",
                solid: SolidParts.frustum(-0.12, -0.55 * radius - 0.0005, 0.012, 0.021),
                finish: { color: [0.05, 0.55, 0.75], shine: 0.5, phongExponent: 30.0 },
            },
        ];
    }
}
