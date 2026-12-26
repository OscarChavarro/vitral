import type { Runnable } from "../../lang/Runnable.js";
import type { ArrayList } from "../ArrayList.js";
import type { Callable } from "./Callable.js";
import type { Future } from "./Future.js";

/** Emulation of `java.util.concurrent.ExecutorService`: runs the submitted tasks. */
export interface ExecutorService {
    /**
    `Executor.execute`. What the task throws is written to `System.err`, as the
    threads of Java do, and does not reach the caller.
    @throws RejectedExecutionException after a shutdown
    @throws NullPointerException when the task is null
    */
    /// BORROW: `task`: task of the caller; must live until it runs
    execute(task: Runnable | (() => void)): void;

    /**
    `submit(Callable)`, `submit(Runnable)` (its future gives null) and
    `submit(Runnable, T)`. A function is a `Callable`, unless there is a result.
    @throws RejectedExecutionException after a shutdown
    @throws NullPointerException when the task is null
    */
    /// BORROW: `task`: task of the caller; must live until it runs
    /// OWN (return): new object; the caller owns it
    submit<T>(task: Callable<T> | (() => T)): Future<T>;
    submit(task: Runnable): Future<null>;
    submit<T>(task: Runnable | (() => void), result: T): Future<T>;

    /** Runs all the tasks. @return their futures, all of them done, in the same order */
    /// BORROW: `tasks`: valid during the call
    /// OWN (return): new object; the caller owns it
    invokeAll<T>(tasks: Iterable<Callable<T> | (() => T)>): ArrayList<Future<T>>;

    /** No more tasks are accepted. */
    shutdown(): void;

    /** As `shutdown`. @return the tasks that did not start */
    /// OWN (return): new object; the caller owns it
    shutdownNow(): ArrayList<Runnable>;
    isShutdown(): boolean;
    /** @return true when it was shut down and no task is running */
    isTerminated(): boolean;
}
