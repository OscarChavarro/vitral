// Support code shared by the tests of this package and the ones of the classes that use it.
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { scatteringArithmetic } from "vsdk/toolkit/environment/material/ScatteringFrame.js";

// Directions leave the surface (`in` back to the light), see PhongLobe.
// Directional functions of the Phong scattering model (plan step 2b of
// RenderPark's VITRAL alignment): conventions, normalization, sampling
// against density, roulette and component masks.
export const UP = new Vector3Dd(0.0, 0.0, 1.0);

// A deterministic low-discrepancy pair: Hammersley points
export function radicalInverse(i: number): number {
    let inverse = 0.0;
    let base = 0.5;
    while (i !== 0) {
        if ((i & 1) !== 0) {
            inverse += base;
        }
        base *= 0.5;
        i >>>= 1;
    }
    return inverse;
}

export function unit(x: number, y: number, z: number): Vector3Dd {
    return scatteringArithmetic.normalize(new Vector3Dd(x, y, z), 1e-6);
}
