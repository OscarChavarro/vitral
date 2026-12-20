import { Throwable } from "../lang/Throwable.js";
import { GeneralSecurityException } from "./GeneralSecurityException.js";

/**
Emulation of `java.security.DigestException`: a message digest can not be
given, for example because the space for it is too short.
*/
export class DigestException extends GeneralSecurityException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "DigestException";
    }
}
