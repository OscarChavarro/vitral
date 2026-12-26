import type { Runnable } from "../../lang/Runnable.js";
import { System } from "../../lang/System.js";
import { identityHashCode } from "../../lang/_IdentityHashCode.js";
import { ArrayList } from "../ArrayList.js";
import { Objects } from "../Objects.js";
import type { Callable } from "./Callable.js";
import type { ExecutorService } from "./ExecutorService.js";
import type { Future } from "./Future.js";
import { FutureTask } from "./FutureTask.js";
import { RejectedExecutionException } from "./RejectedExecutionException.js";

/**
The executor of `Executors.newFixedThreadPool`. Each task runs when it is
submitted, in the thread of the caller, as in the C++ port without POSIX
threads: a function can not be sent to a worker.
*/
export class _FixedThreadPoolExecutor implements ExecutorService {
    private static numberOfPools = 0;

    private readonly poolNumber: number;
    private stopped = false;
    private activeTasks = 0;
    private completedTasks = 0;

    /** @param numberOfThreads size of the pool that `toString` tells, as Java */
    public constructor(private readonly numberOfThreads: number) {
        this.poolNumber = ++_FixedThreadPoolExecutor.numberOfPools;
    }

    public execute(task: Runnable | (() => void)): void {
        Objects.requireNonNull(task);
        if (this.stopped) {
            throw new RejectedExecutionException("Task " + task + " rejected from " + this);
        }
        this.activeTasks++;
        try {
            if (typeof task === "function") {
                task();
            } else {
                task.run();
            }
        } catch (error) {
            System.err.println('Exception in thread "pool-' + this.poolNumber + '-thread-1" ' + error);
        } finally {
            this.activeTasks--;
            this.completedTasks++;
        }
    }

    public submit<T>(task: Callable<T> | (() => T)): Future<T>;
    public submit(task: Runnable): Future<null>;
    public submit<T>(task: Runnable | (() => void), result: T): Future<T>;
    public submit<T>(task: Callable<T> | Runnable | (() => T) | (() => void), ...result: T[]): Future<T | null> {
        Objects.requireNonNull(task);
        let future: FutureTask<T | null>;
        if (result.length > 0) {
            future = new FutureTask<T | null>(task as Runnable, result[0]!);
        } else if (typeof task === "function" || "call" in task) {
            future = new FutureTask<T | null>(task as Callable<T>);
        } else {
            future = new FutureTask<T | null>(task, null);
        }
        this.execute(future);
        return future;
    }

    public invokeAll<T>(tasks: Iterable<Callable<T> | (() => T)>): ArrayList<Future<T>> {
        const futures = new ArrayList<Future<T>>();
        for (const task of tasks) {
            futures.add(this.submit(task));
        }
        return futures;
    }

    public shutdown(): void {
        this.stopped = true;
    }

    /** No task waits, so none is given back. */
    public shutdownNow(): ArrayList<Runnable> {
        this.stopped = true;
        return new ArrayList<Runnable>();
    }

    public isShutdown(): boolean {
        return this.stopped;
    }

    public isTerminated(): boolean {
        return this.stopped && this.activeTasks === 0;
    }

    public toString(): string {
        const state = this.isTerminated() ? "Terminated" : this.stopped ? "Shutting down" : "Running";
        const poolSize = this.isTerminated()
            ? 0
            : Math.min(this.numberOfThreads, this.activeTasks + this.completedTasks);
        return (
            `java.util.concurrent.ThreadPoolExecutor@${identityHashCode(this).toString(16)}[${state}, ` +
            `pool size = ${poolSize}, active threads = ${this.activeTasks}, queued tasks = 0, ` +
            `completed tasks = ${this.completedTasks}]`
        );
    }
}
