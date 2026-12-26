import { Exception } from "./Exception.js";
import { Throwable } from "./Throwable.js";

/** `java.lang.ClassNotFoundException`: there is no class with a name. */
export class ClassNotFoundException extends Exception {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "ClassNotFoundException";
    }
}
