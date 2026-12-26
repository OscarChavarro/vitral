import { Error } from "./Error.js";
import type { Throwable } from "./Throwable.js";

/**
`java.lang.VirtualMachineError`: there are no resources left to continue.
*/
export abstract class VirtualMachineError extends Error {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "VirtualMachineError";
    }
}
