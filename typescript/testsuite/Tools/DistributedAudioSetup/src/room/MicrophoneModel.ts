import { Vector3Dd, type PolyhedralBoundedSolid } from "@vitral/base";
import { SolidParts, type SolidPart, type SurfaceFinish } from "./SolidParts";

/**
A microphone of voice on its stand, in meters: it stands on the plane Z = 0, with its pole at the origin, and it looks
to +X and up. The stand has its real size, and the microphone is `ENLARGEMENT` times larger, to be seen from the other
side of a room.

The stand is the union of a round base and a pole. The microphone is a solid of revolution, with a grille that is the
union of a sphere and a ring, and it is held by a clip: a cylinder joined with a block, less the place of the
microphone.
*/
export class MicrophoneModel {
    /** Height of the clip, where the pole ends */
    public static readonly HEIGHT = 1.1;
    public static readonly BASE_RADIUS = 0.14;

    private static readonly ENLARGEMENT = 1.8;
    private static readonly POLE_RADIUS = 0.011;
    /** Angle of the microphone over the horizon */
    private static readonly ELEVATION = (35.0 * Math.PI) / 180.0;
    /** The place of the microphone where the clip holds it, from its lower end */
    private static readonly GRIP = 0.075;

    private constructor() {}

    public static createParts(): SolidPart[] {
        const model = MicrophoneModel;
        const steel: SurfaceFinish = { color: [0.45, 0.46, 0.5], shine: 0.8, phongExponent: 60.0 };
        const black: SurfaceFinish = { color: [0.09, 0.09, 0.1], shine: 0.4, phongExponent: 30.0 };
        const grille: SurfaceFinish = { color: [0.68, 0.69, 0.72], shine: 0.5, phongExponent: 15.0 };
        const red: SurfaceFinish = { color: [0.75, 0.1, 0.08], shine: 0.4, phongExponent: 30.0 };
        return [
            { name: "stand", solid: model.createStand(), finish: steel },
            { name: "clip", solid: model.createClip(), finish: red },
            { name: "handle", solid: model.hold(model.createHandle()), finish: black },
            { name: "grille", solid: model.hold(model.createGrille()), finish: grille },
        ];
    }

    private static createStand(): PolyhedralBoundedSolid {
        const model = MicrophoneModel;
        const base = SolidParts.revolve([
            [0.0, 0.0],
            [0.0, model.BASE_RADIUS],
            [0.012, model.BASE_RADIUS],
            [0.022, 0.8 * model.BASE_RADIUS],
            [0.032, 0.2 * model.BASE_RADIUS],
            [0.06, 0.16 * model.BASE_RADIUS],
            [0.06, 0.0],
        ]);
        const collar = SolidParts.cylinder(0.5 * model.HEIGHT, 0.5 * model.HEIGHT + 0.07, 1.7 * model.POLE_RADIUS);
        const pole = SolidParts.cylinder(0.03, model.HEIGHT - 0.03, model.POLE_RADIUS);
        return SolidParts.raise(SolidParts.union(base, pole, collar), Math.PI / 2.0);
    }

    private static createHandle(): PolyhedralBoundedSolid {
        const scale = MicrophoneModel.ENLARGEMENT;
        return SolidParts.revolve([
            [0.0, 0.0],
            [0.0, 0.01 * scale],
            [0.004 * scale, 0.0115 * scale],
            [0.12 * scale, 0.017 * scale],
            [0.128 * scale, 0.02 * scale],
            [0.14 * scale, 0.02 * scale],
            [0.14 * scale, 0.0],
        ]);
    }

    private static createGrille(): PolyhedralBoundedSolid {
        const scale = MicrophoneModel.ENLARGEMENT;
        const ball = SolidParts.subtract(
            SolidParts.sphere(0.16 * scale, 0.026 * scale),
            SolidParts.cylinder(0.12 * scale, 0.1405 * scale, 0.03 * scale),
        );
        return SolidParts.union(ball, SolidParts.cylinder(0.157 * scale, 0.163 * scale, 0.0275 * scale));
    }

    private static createClip(): PolyhedralBoundedSolid {
        const model = MicrophoneModel;
        const scale = model.ENLARGEMENT;
        const half = 0.015 * scale;
        const center = model.GRIP * scale;
        const ring = SolidParts.cylinder(center - half, center + half, 0.021 * scale);
        const block = SolidParts.box(
            new Vector3Dd(center - 0.6 * half, -0.4 * half, -0.036 * scale),
            new Vector3Dd(center + 0.6 * half, 0.4 * half, -0.01 * scale),
        );
        const place = SolidParts.cylinder(center - 2.0 * half, center + 2.0 * half, 0.0165 * scale);
        return model.hold(SolidParts.subtract(SolidParts.union(ring, block), place));
    }

    /** Takes a piece of the microphone, made along the X axis, to its place over the pole */
    private static hold(solid: PolyhedralBoundedSolid): PolyhedralBoundedSolid {
        const model = MicrophoneModel;
        SolidParts.place(solid, -model.GRIP * model.ENLARGEMENT, 0.0, 0.0);
        SolidParts.raise(solid, model.ELEVATION);
        return SolidParts.place(solid, 0.0, 0.0, model.HEIGHT + 0.02);
    }
}
