import type { Throwable } from "../../../../../java/lang/Throwable.js";
import { IllegalArgumentException } from "../../../../../java/lang/IllegalArgumentException.js";

/** The degree, the knots, the multiplicities, the poles or the weights do not define a B-spline. */
export class InvalidBSplineException extends IllegalArgumentException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "InvalidBSplineException";
    }
}
