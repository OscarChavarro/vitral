// References:
// [BRON2001] Bronnimann, H., Burnikel, C. and Pion, S. "Interval arithmetic
//     yields efficient dynamic filters for computational geometry". Discrete
//     Applied Mathematics 109(1-2), 2001, pp. 25-47.

import { VSDKFatalException } from "../../../../../../common/VSDKFatalException.js";
import { CsgDyadic } from "../../../../../scene/csg/CsgDyadic.js";
import type { _PlanarNumber } from "./_PlanarNumber.js";

/**
Number without rounding errors: last step of the cascade of section [BRON2001].2. Its capacity
is enough for the polynomials of `_PlanarPredicates` with any finite coordinates.
*/
export class _ExactNumber implements _PlanarNumber<_ExactNumber> {
    private readonly number: CsgDyadic = new CsgDyadic();

    public constructor(value?: number) {
        if (value !== undefined) {
            _ExactNumber.check(CsgDyadic.fromDouble(value, this.number));
        }
    }

    private static check(succeeded: boolean): void {
        if (!succeeded) {
            throw new VSDKFatalException("The coordinates of the points must be finite");
        }
    }

    public add(other: _ExactNumber): _ExactNumber {
        const result = new _ExactNumber();
        _ExactNumber.check(CsgDyadic.add(this.number, other.number, result.number));
        return result;
    }

    public subtract(other: _ExactNumber): _ExactNumber {
        const result = new _ExactNumber();
        _ExactNumber.check(CsgDyadic.subtract(this.number, other.number, result.number));
        return result;
    }

    public multiply(other: _ExactNumber): _ExactNumber {
        const result = new _ExactNumber();
        _ExactNumber.check(CsgDyadic.multiply(this.number, other.number, result.number));
        return result;
    }

    public findSign(): number | null {
        return this.number.getSign();
    }
}
