import { Exception } from "../lang/Exception.js";
import { Throwable } from "../lang/Throwable.js";

/**
Emulation of `java.security.GeneralSecurityException`: the parent of the
exceptions of the security classes.
*/
export class GeneralSecurityException extends Exception {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "GeneralSecurityException";
    }
}
