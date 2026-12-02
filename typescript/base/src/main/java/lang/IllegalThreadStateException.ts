import { IllegalArgumentException } from "./IllegalArgumentException.js";

export class IllegalThreadStateException extends IllegalArgumentException {
    public constructor(message?: string) {
        super(message);
        this.name = "IllegalThreadStateException";
    }
}
