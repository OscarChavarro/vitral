import { Vector3Dd, type PolyhedralBoundedSolid } from "@vitral/base";
import { SolidParts, type SolidPart, type SurfaceFinish } from "./SolidParts";

/**
A loudspeaker of one unit, in meters: a closed box, almost a cube, that stands on the plane Z = 0, centered at the
origin, and whose front looks to +X.

The box is a prism with its front edges cut, less the hole of the unit. In the hole there is a cone, a cylinder less a
frustum; a dome, a sphere cut by a box; and a frame, a frustum less a cylinder.
*/
export class LoudspeakerModel {
    public static readonly DEPTH = 0.34;
    public static readonly WIDTH = 0.36;
    public static readonly HEIGHT = 0.38;

    private static readonly CHAMFER = 0.03;
    private static readonly RADIUS = 0.122;
    private static readonly DOME_RADIUS = 0.039;
    private static readonly FRAME_RADIUS = 0.143;
    private static readonly HOLE_DEPTH = 0.05;
    private static readonly FRAME_THICKNESS = 0.008;
    /** What separates two pieces that are one inside the other */
    private static readonly GAP = 0.001;
    /** How much a solid that is subtracted goes out of the other */
    private static readonly EXCESS = 0.01;

    private constructor() {}

    public static createParts(): SolidPart[] {
        const model = LoudspeakerModel;
        const wood: SurfaceFinish = { color: [0.66, 0.4, 0.2], shine: 0.25, phongExponent: 30.0 };
        const paper: SurfaceFinish = { color: [0.2, 0.2, 0.22], shine: 0.2, phongExponent: 10.0 };
        const metal: SurfaceFinish = { color: [0.62, 0.64, 0.68], shine: 0.8, phongExponent: 60.0 };
        return [
            { name: "box", solid: model.createBox(), finish: wood },
            { name: "cone", solid: model.createCone(), finish: paper },
            { name: "dome", solid: model.createDome(), finish: metal },
            { name: "frame", solid: model.createFrame(), finish: metal },
        ];
    }

    private static createBox(): PolyhedralBoundedSolid {
        const model = LoudspeakerModel;
        const front = model.DEPTH / 2.0;
        const side = model.WIDTH / 2.0;
        const cut = model.CHAMFER;
        const body = SolidParts.prism(
            [
                [-front, -side],
                [front - cut, -side],
                [front, cut - side],
                [front, side - cut],
                [front - cut, side],
                [-front, side],
            ],
            0.0,
            model.HEIGHT,
        );
        const hole = SolidParts.cylinder(front - model.HOLE_DEPTH, front + model.EXCESS, model.RADIUS);
        return SolidParts.subtract(body, model.raise(hole));
    }

    private static createCone(): PolyhedralBoundedSolid {
        const model = LoudspeakerModel;
        const front = model.DEPTH / 2.0 - model.GAP;
        const back = model.DEPTH / 2.0 - model.HOLE_DEPTH + model.GAP;
        const block = SolidParts.cylinder(back, front, model.RADIUS - model.GAP);
        const air = SolidParts.frustum(
            back + model.EXCESS,
            front + model.EXCESS,
            model.DOME_RADIUS,
            1.02 * model.RADIUS,
        );
        return model.raise(SolidParts.subtract(block, air));
    }

    /** The half of a sphere that is over the bottom of the cone */
    private static createDome(): PolyhedralBoundedSolid {
        const model = LoudspeakerModel;
        const bottom = model.DEPTH / 2.0 - model.HOLE_DEPTH + model.GAP + model.EXCESS;
        const radius = 0.97 * model.DOME_RADIUS;
        const half = SolidParts.intersect(
            SolidParts.sphere(bottom, radius),
            SolidParts.box(
                new Vector3Dd(bottom + model.GAP, -2.0 * radius, -2.0 * radius),
                new Vector3Dd(bottom + 2.0 * radius, 2.0 * radius, 2.0 * radius),
            ),
        );
        return model.raise(half);
    }

    private static createFrame(): PolyhedralBoundedSolid {
        const model = LoudspeakerModel;
        const front = model.DEPTH / 2.0;
        const outer = model.FRAME_RADIUS;
        const ring = SolidParts.frustum(front - model.GAP, front + model.FRAME_THICKNESS, outer, 0.98 * outer);
        const inside = SolidParts.cylinder(front - model.EXCESS, front + 2.0 * model.EXCESS, 0.96 * model.RADIUS);
        return model.raise(SolidParts.subtract(ring, inside));
    }

    /** Takes a piece of the unit, made around the X axis, to the middle of the front */
    private static raise(solid: PolyhedralBoundedSolid): PolyhedralBoundedSolid {
        return SolidParts.place(solid, 0.0, 0.0, LoudspeakerModel.HEIGHT / 2.0);
    }
}
