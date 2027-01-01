import { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";

/**
 * Weights of the poles of a curve or a surface that is not rational: all of them are 1.
 *
 * The arrays are views of a constant one that all the curves and surfaces share, so they take no memory; only one that is
 * larger than getMaximumSize has its own memory. Do not modify their elements.
 */
export class UnitWeights {
    private static readonly MAXIMUM_SIZE: number = 2049;
    private static readonly SHARED_WEIGHTS: Float64Array = UnitWeights.createSharedWeights();

    /** Number of elements of the shared array. */
    public static getMaximumSize(): number {
        return UnitWeights.MAXIMUM_SIZE;
    }

    /** Weights with indices from 1 to numberOfPoles. */
    public static forCurve(numberOfPoles: number): RangedArrayOfDoubles {
        if (numberOfPoles <= UnitWeights.getMaximumSize()) {
            return new RangedArrayOfDoubles(UnitWeights.SHARED_WEIGHTS, 0, 1, numberOfPoles);
        }
        const result = new RangedArrayOfDoubles(1, numberOfPoles);
        result.init(1.0);
        return result;
    }

    /** Weights with indices from 1 to numberOfUPoles and from 1 to numberOfVPoles. */
    public static forSurface(numberOfUPoles: number, numberOfVPoles: number): RangedArray2DOfDoubles {
        if (numberOfUPoles * numberOfVPoles <= UnitWeights.getMaximumSize()) {
            return new RangedArray2DOfDoubles(UnitWeights.SHARED_WEIGHTS, 0, 1, numberOfUPoles, 1, numberOfVPoles);
        }
        const result = new RangedArray2DOfDoubles(1, numberOfUPoles, 1, numberOfVPoles);
        result.init(1.0);
        return result;
    }

    private static createSharedWeights(): Float64Array {
        const weights = new Float64Array(UnitWeights.MAXIMUM_SIZE);
        weights.fill(1.0);
        return weights;
    }
}
