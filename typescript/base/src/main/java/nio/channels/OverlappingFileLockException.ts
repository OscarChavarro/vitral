import { IllegalStateException } from "../../lang/IllegalStateException.js";

/**
Emulation of `java.nio.channels.OverlappingFileLockException`: this program
already has a lock of the file.
*/
export class OverlappingFileLockException extends IllegalStateException {
    public constructor() {
        super();
        this.name = "OverlappingFileLockException";
    }
}
