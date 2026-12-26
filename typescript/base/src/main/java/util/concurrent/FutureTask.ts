import { IllegalStateException } from "../../lang/IllegalStateException.js";
import type { Runnable } from "../../lang/Runnable.js";
import { RuntimeException } from "../../lang/RuntimeException.js";
import { Throwable } from "../../lang/Throwable.js";
import { identityHashCode } from "../../lang/_IdentityHashCode.js";
import { Objects } from "../Objects.js";
import type { Callable } from "./Callable.js";
import { CancellationException } from "./CancellationException.js";
import { ExecutionException } from "./ExecutionException.js";
import type { Future } from "./Future.js";

/**
Emulation of `java.util.concurrent.FutureTask`: runs a task once and keeps its
result, or what it threw.

`get` does not wait (see `Future`). The result of an asynchronous function is
its promise: the task ends when the function returns it, and the caller awaits
what `get` gives.
*/
export class FutureTask<T> implements Runnable, Future<T> {
    /// BORROW: task of the caller; null after it ran or was cancelled
    private callableRef: Callable<T> | (() => T) | null;
    private state: "new" | "normal" | "exceptional" | "cancelled" = "new";
    private isRunning = false;
    private result: T | undefined;
    private failure: Throwable | undefined;

    /**
    `FutureTask(Callable)` and `FutureTask(Runnable, V)`.
    @param task a `Callable` or a function; a `Runnable` when there is a result
    @param result what `get` gives after a `Runnable`
    @throws NullPointerException when the task is null
    */
    /// BORROW: `task`: task of the caller; must live until it runs
    public constructor(task: Callable<T> | (() => T));
    public constructor(task: Runnable | (() => void), result: T);
    public constructor(task: Callable<T> | Runnable | (() => T) | (() => void), ...result: T[]) {
        Objects.requireNonNull(task);
        this.callableRef = result.length === 0 ? (task as Callable<T>) : FutureTask.adapt(task as Runnable, result[0]!);
    }

    private static adapt<T>(taskRef: Runnable | (() => void), result: T): () => T {
        return () => {
            if (typeof taskRef === "function") {
                taskRef();
            } else {
                taskRef.run();
            }
            return result;
        };
    }

    /** What is not a `Throwable`, as a `TypeError` of the engine, is the ES `cause` of a `RuntimeException`. */
    private static toThrowable(error: unknown): Throwable {
        if (error instanceof Throwable) {
            return error;
        }
        const wrapper = new RuntimeException(globalThis.String(error));
        (wrapper as { cause?: unknown }).cause = error;
        return wrapper;
    }

    /** Runs the task, unless it already ran, is running or was cancelled. It does not throw what the task throws. */
    public run(): void {
        const task = this.callableRef;
        if (this.state !== "new" || this.isRunning || task === null) {
            return;
        }
        this.isRunning = true;
        try {
            this.set(typeof task === "function" ? task() : task.call());
        } catch (error) {
            this.setException(FutureTask.toThrowable(error));
        } finally {
            this.isRunning = false;
        }
    }

    /** Gives the result, unless the task ended or was cancelled before. */
    protected set(value: T): void {
        if (this.state === "new") {
            this.result = value;
            this.finish("normal");
        }
    }

    /** Ends with an exception, unless the task ended or was cancelled before. */
    protected setException(failure: Throwable): void {
        if (this.state === "new") {
            this.failure = failure;
            this.finish("exceptional");
        }
    }

    /** Called once, when the task ends in any way. It does nothing: it is for the subclasses. */
    protected done(): void {}

    private finish(state: "normal" | "exceptional" | "cancelled"): void {
        this.state = state;
        this.callableRef = null;
        this.done();
    }

    public cancel(_mayInterruptIfRunning: boolean): boolean {
        if (this.state !== "new") {
            return false;
        }
        this.finish("cancelled");
        return true;
    }

    public isCancelled(): boolean {
        return this.state === "cancelled";
    }

    public isDone(): boolean {
        return this.state !== "new";
    }

    /// BORROW (return): result of the task
    public get(): T {
        switch (this.state) {
            case "normal":
                return this.result as T;
            case "exceptional":
                throw new ExecutionException(this.failure);
            case "cancelled":
                throw new CancellationException();
            default:
                throw new IllegalStateException("The task did not end, and JavaScript can not wait for it");
        }
    }

    public toString(): string {
        let status = "[Not completed, task = " + this.callableRef + "]";
        if (this.state === "normal") {
            status = "[Completed normally]";
        } else if (this.state === "exceptional") {
            status = "[Completed exceptionally: " + this.failure + "]";
        } else if (this.state === "cancelled") {
            status = "[Cancelled]";
        }
        return "java.util.concurrent.FutureTask@" + identityHashCode(this).toString(16) + status;
    }
}
