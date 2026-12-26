import { RuntimeException } from "./RuntimeException.js";

/**
Java's `java.lang.IllegalMonitorStateException`: a thread released, waited on or
signalled a lock that it does not hold.
*/
export class IllegalMonitorStateException extends RuntimeException {
    public constructor(message?: string) {
        super(message);
        this.name = "IllegalMonitorStateException";
    }
}
