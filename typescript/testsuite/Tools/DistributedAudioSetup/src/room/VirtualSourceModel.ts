import { SolidParts, type SolidPart } from "./SolidParts";

/**
A source of the virtual world, in meters: a point that sends its sound to all sides, which is the origin. It is a ball
with a hole through it in each axis, a sphere less three cylinders, and another ball inside.
*/
export class VirtualSourceModel {
    public static readonly RADIUS = 0.13;

    private constructor() {}

    public static createParts(): SolidPart[] {
        const radius = VirtualSourceModel.RADIUS;
        const hole = (): ReturnType<typeof SolidParts.cylinder> =>
            SolidParts.cylinder(-1.5 * radius, 1.5 * radius, 0.45 * radius);
        const shell = SolidParts.subtract(
            SolidParts.sphere(0.0, radius),
            hole(),
            SolidParts.raise(hole(), Math.PI / 2.0),
            SolidParts.turn(hole(), Math.PI / 2.0),
        );
        return [
            { name: "shell", solid: shell, finish: { color: [0.95, 0.5, 0.1], shine: 0.4, phongExponent: 30.0 } },
            {
                name: "core",
                solid: SolidParts.sphere(0.0, 0.6 * radius),
                finish: { color: [1.0, 0.9, 0.5], shine: 0.3, phongExponent: 10.0 },
            },
        ];
    }
}
