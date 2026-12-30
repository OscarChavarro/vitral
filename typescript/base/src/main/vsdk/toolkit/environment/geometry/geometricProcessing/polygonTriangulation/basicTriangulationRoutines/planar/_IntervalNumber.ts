// References:
// [BRON2001] Bronnimann, H., Burnikel, C. and Pion, S. "Interval arithmetic
//     yields efficient dynamic filters for computational geometry". Discrete
//     Applied Mathematics 109(1-2), 2001, pp. 25-47.

import { FloatingInterval } from "../../../../../../mathCore/numerics/FloatingInterval.js";
import type { _PlanarNumber } from "./_PlanarNumber.js";

/**
Number known to be inside of an interval: dynamic filter of section [BRON2001].3.1. With respect
to the article, that changes the rounding mode of the processor, `FloatingInterval` keeps it and
moves each bound to the next double precision number.
*/
export class _IntervalNumber implements _PlanarNumber<_IntervalNumber> {
    private readonly interval: FloatingInterval;

    public constructor(value: number | FloatingInterval) {
        this.interval = typeof value === "number" ? FloatingInterval.exact(value) : value;
    }

    public add(other: _IntervalNumber): _IntervalNumber {
        return new _IntervalNumber(this.interval.add(other.interval));
    }

    public subtract(other: _IntervalNumber): _IntervalNumber {
        return new _IntervalNumber(this.interval.subtract(other.interval));
    }

    public multiply(other: _IntervalNumber): _IntervalNumber {
        return new _IntervalNumber(this.interval.multiply(other.interval));
    }

    /**
    Returns null when the interval does not determine the sign, that is the answer "NO IDEA"
    of section [BRON2001].3.2. A zero is only certified by the interval that has a single point.
    */
    public findSign(): number | null {
        if (!this.interval.isValid()) {
            return null;
        }
        if (this.interval.getLower() > 0.0) {
            return 1;
        } else if (this.interval.getUpper() < 0.0) {
            return -1;
        } else if (this.interval.getLower() === 0.0 && this.interval.getUpper() === 0.0) {
            return 0;
        }
        return null;
    }
}
