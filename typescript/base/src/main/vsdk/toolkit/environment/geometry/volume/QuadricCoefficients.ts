import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { QuadricSurface } from "./QuadricSurface.js";

// The ten coefficients of a QuadricSurface by value, for tables that are read
// in the innermost loop of a ray query without visiting the surface object.
// It has the accessors that QuadricRayExpansion reads.
export class QuadricCoefficients {
    private readonly square: Vector3Dd;
    private readonly mixed: Vector3Dd;
    private readonly linear: Vector3Dd;
    private readonly constant: number;

    public constructor(surface: QuadricSurface | null = null) {
        this.square = surface !== null ? surface.squareCoefficients() : new Vector3Dd();
        this.mixed = surface !== null ? surface.mixedCoefficients() : new Vector3Dd();
        this.linear = surface !== null ? surface.linearCoefficients() : new Vector3Dd();
        this.constant = surface !== null ? surface.constantCoefficient() : 0.0;
    }

    public squareCoefficients(): Vector3Dd {
        return this.square;
    }

    public mixedCoefficients(): Vector3Dd {
        return this.mixed;
    }

    public linearCoefficients(): Vector3Dd {
        return this.linear;
    }

    public constantCoefficient(): number {
        return this.constant;
    }
}
