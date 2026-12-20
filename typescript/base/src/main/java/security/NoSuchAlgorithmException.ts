import { Throwable } from "../lang/Throwable.js";
import { GeneralSecurityException } from "./GeneralSecurityException.js";

/**
Emulation of `java.security.NoSuchAlgorithmException`: an algorithm is asked
for by a name that is not one of the available ones.
*/
export class NoSuchAlgorithmException extends GeneralSecurityException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "NoSuchAlgorithmException";
    }
}
