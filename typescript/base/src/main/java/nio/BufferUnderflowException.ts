import { RuntimeException } from "../lang/RuntimeException.js";

/**
Emulation of `java.nio.BufferUnderflowException`: a relative get operation
reaches the limit of its buffer.
*/
export class BufferUnderflowException extends RuntimeException {
    public constructor() {
        super();
        this.name = "BufferUnderflowException";
    }
}
