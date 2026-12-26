import type { Runnable } from "../../lang/Runnable.js";
import type { Thread } from "../../lang/Thread.js";

/**
Emulation of `java.util.concurrent.ThreadFactory`: makes the threads of an
executor.
*/
export interface ThreadFactory {
    /**
    @param taskRef what the thread runs; it belongs to the executor
    @return a thread that is not started yet
    */
    /// BORROW: `taskRef`: task of the caller; must live until its `run` ends
    /// OWN (return): new object; the caller owns it
    newThread(taskRef: Runnable): Thread<null, null>;
}
