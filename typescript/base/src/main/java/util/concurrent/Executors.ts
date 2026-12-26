import { IllegalArgumentException } from "../../lang/IllegalArgumentException.js";
import { Objects } from "../Objects.js";
import type { ExecutorService } from "./ExecutorService.js";
import type { ThreadFactory } from "./ThreadFactory.js";
import { _FixedThreadPoolExecutor } from "./_FixedThreadPoolExecutor.js";

/**
Emulation of `java.util.concurrent.Executors`.

The tasks do not run at the same time: each one runs, up to its end, when it is
submitted. For parallel work use `BrowserWorkerExecutor` or `NodeWorkerExecutor`.
*/
export class Executors {
    private constructor() {}

    /**
    @param threadFactoryRef only checked: the pool makes no threads, so it is
    never called, as in the C++ port without POSIX threads
    @throws IllegalArgumentException when the number of threads is not positive
    @throws NullPointerException when the factory is null
    */
    /// BORROW: `threadFactoryRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static newFixedThreadPool(numberOfThreads: number, threadFactoryRef?: ThreadFactory): ExecutorService {
        if (!(numberOfThreads > 0)) {
            throw new IllegalArgumentException();
        }
        if (threadFactoryRef !== undefined) {
            Objects.requireNonNull(threadFactoryRef);
        }
        return new _FixedThreadPoolExecutor(numberOfThreads);
    }
}
