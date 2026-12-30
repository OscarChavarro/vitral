import {
    ArrayList,
    Matrix4x4d,
    PolyhedralBoundedSolid,
    PolyhedralBoundedSolidEulerConstructions,
    PolyhedralBoundedSolidEulerOperators,
    PolyhedralBoundedSolidModeler,
    Vector3Dd,
} from "@vitral/base";

/** How the surface of a piece looks, in plain data, because the models are made in a worker */
export interface SurfaceFinish {
    /** Red, green and blue, from 0 to 1 */
    readonly color: readonly [number, number, number];
    readonly shine: number;
    readonly phongExponent: number;
}

/** A piece of a model: a solid of one material */
export interface SolidPart {
    readonly name: string;
    readonly solid: PolyhedralBoundedSolid;
    readonly finish: SurfaceFinish;
}

/**
The operations that the models of the devices are made with, over the ones of `PolyhedralBoundedSolid`: solids of
revolution around the X axis, prisms, and set operations of several solids. Lengths are meters.
*/
export class SolidParts {
    /** Sides of a circle: few of them look round, with the normals that `SolidMesh` gives them */
    public static readonly SIDES = 16;

    private constructor() {}

    /**
    The solid of revolution of a profile around the X axis, by the rotational sweep of its wire. The wire goes from
    the last point to the first: the other way, the faces of the solid would look to its inside, and the set
    operations would give the wrong part.
    @param profile `[x, radius]` of each point, by increasing x; the first and the last ones are in the axis
    @param sides sides of its circles
    */
    public static revolve(
        profile: readonly (readonly [number, number])[],
        sides = SolidParts.SIDES,
    ): PolyhedralBoundedSolid {
        const solid = new PolyhedralBoundedSolid();
        [...profile].reverse().forEach(([x, radius], i) => {
            const point = new Vector3Dd(x, radius, 0.0);
            if (i === 0) {
                PolyhedralBoundedSolidEulerOperators.mvfs(solid, point, 1, 1);
            } else {
                PolyhedralBoundedSolidEulerOperators.smev(solid, 1, i, i + 1, point);
            }
        });
        PolyhedralBoundedSolidModeler.rotationalSweepExtrudeWireAroundXAxis(solid, sides);
        return solid;
    }

    /** A cone cut by two planes, or a cylinder when both radii are the same, with its axis in X */
    public static frustum(
        start: number,
        end: number,
        startRadius: number,
        endRadius: number,
        sides = SolidParts.SIDES,
    ): PolyhedralBoundedSolid {
        return SolidParts.revolve(
            [
                [start, 0.0],
                [start, startRadius],
                [end, endRadius],
                [end, 0.0],
            ],
            sides,
        );
    }

    public static cylinder(
        start: number,
        end: number,
        radius: number,
        sides = SolidParts.SIDES,
    ): PolyhedralBoundedSolid {
        return SolidParts.frustum(start, end, radius, radius, sides);
    }

    /** A sphere with its center in the X axis */
    public static sphere(center: number, radius: number): PolyhedralBoundedSolid {
        const steps = SolidParts.SIDES / 2;
        const profile: [number, number][] = [];
        for (let i = 0; i <= steps; i++) {
            const angle = (Math.PI * i) / steps;
            const isPole = i === 0 || i === steps;
            profile.push([center - radius * Math.cos(angle), isPole ? 0.0 : radius * Math.sin(angle)]);
        }
        return SolidParts.revolve(profile);
    }

    /**
    A vertical prism.
    @param outline `[x, y]` of each corner, counterclockwise seen from above
    */
    public static prism(
        outline: readonly (readonly [number, number])[],
        bottom: number,
        top: number,
    ): PolyhedralBoundedSolid {
        const corners = new ArrayList<Vector3Dd>();
        for (const [x, y] of outline) {
            corners.add(new Vector3Dd(x, y, bottom));
        }
        return PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(corners, top - bottom);
    }

    /** A box between two opposite corners */
    public static box(from: Vector3Dd, to: Vector3Dd): PolyhedralBoundedSolid {
        return SolidParts.prism(
            [
                [from.x(), from.y()],
                [to.x(), from.y()],
                [to.x(), to.y()],
                [from.x(), to.y()],
            ],
            from.z(),
            to.z(),
        );
    }

    public static union(first: PolyhedralBoundedSolid, ...others: PolyhedralBoundedSolid[]): PolyhedralBoundedSolid {
        return SolidParts.operate(first, others, PolyhedralBoundedSolidModeler.UNION);
    }

    public static subtract(first: PolyhedralBoundedSolid, ...others: PolyhedralBoundedSolid[]): PolyhedralBoundedSolid {
        return SolidParts.operate(first, others, PolyhedralBoundedSolidModeler.SUBTRACT);
    }

    public static intersect(
        first: PolyhedralBoundedSolid,
        ...others: PolyhedralBoundedSolid[]
    ): PolyhedralBoundedSolid {
        return SolidParts.operate(first, others, PolyhedralBoundedSolidModeler.INTERSECTION);
    }

    /** Moves a solid, and gives it */
    public static place(solid: PolyhedralBoundedSolid, x: number, y: number, z: number): PolyhedralBoundedSolid {
        return SolidParts.transform(solid, new Matrix4x4d().translation(x, y, z));
    }

    /** Turns a solid in its vertical plane, from the X axis to the Z axis, and gives it */
    public static raise(solid: PolyhedralBoundedSolid, angle: number): PolyhedralBoundedSolid {
        return SolidParts.transform(solid, new Matrix4x4d().axisRotation(angle, 0.0, -1.0, 0.0));
    }

    /** Turns a solid around the Z axis, and gives it */
    public static turn(solid: PolyhedralBoundedSolid, angle: number): PolyhedralBoundedSolid {
        return SolidParts.transform(solid, new Matrix4x4d().axisRotation(angle, 0.0, 0.0, 1.0));
    }

    private static transform(solid: PolyhedralBoundedSolid, transformation: Matrix4x4d): PolyhedralBoundedSolid {
        PolyhedralBoundedSolidModeler.applyTransformation(solid, transformation);
        return solid;
    }

    /**
    The strict validation of each result, which compares every pair of faces, is left to the tests: the models are
    always the same.
    */
    private static operate(
        first: PolyhedralBoundedSolid,
        others: readonly PolyhedralBoundedSolid[],
        operation: number,
    ): PolyhedralBoundedSolid {
        return others.reduce(
            (result, other) => PolyhedralBoundedSolidModeler.setOp(result, other, operation, false, true, false),
            first,
        );
    }
}
