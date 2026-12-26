import { VirtualMachineError } from "./VirtualMachineError.js";

/**
`java.lang.OutOfMemoryError`, thrown also when the system makes no thread. As
in Java, it takes no cause.
*/
export class OutOfMemoryError extends VirtualMachineError {
    public constructor(message?: string) {
        super(message);
        this.name = "OutOfMemoryError";
    }
}
