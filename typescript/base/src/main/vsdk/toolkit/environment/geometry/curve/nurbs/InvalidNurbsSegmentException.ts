import type { Throwable } from "../../../../../../java/lang/Throwable.js";
import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";

/** The part of a curve or a surface between two parameters does not exist: it is empty, or longer than the period. */
export class InvalidNurbsSegmentException extends IllegalArgumentException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "InvalidNurbsSegmentException";
    }
}
