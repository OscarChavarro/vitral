import { afterEach, describe, expect, it, vi } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { NullPointerException } from "java/lang/NullPointerException.js";
import { RuntimeException } from "java/lang/RuntimeException.js";
import { System } from "java/lang/System.js";
import { CancellationException } from "java/util/concurrent/CancellationException.js";
import { ExecutionException } from "java/util/concurrent/ExecutionException.js";
import { Executors } from "java/util/concurrent/Executors.js";
import type { Future } from "java/util/concurrent/Future.js";
import { FutureTask } from "java/util/concurrent/FutureTask.js";
import { RejectedExecutionException } from "java/util/concurrent/RejectedExecutionException.js";

const NOTHING = null as never;

function failureOf(future: Future<unknown>): ExecutionException {
    try {
        future.get();
    } catch (error) {
        if (error instanceof ExecutionException) {
            return error;
        }
        throw error;
    }
    throw new RuntimeException("The task did not fail");
}

// The expected values are those of the JDK 17, except where the text says that it waits
describe("ExecutorsTest", () => {
    afterEach(() => {
        vi.restoreAllMocks();
    });

    it("SubmitGivesTheResult", async () => {
        const executor = Executors.newFixedThreadPool(2);
        const calls: number[] = [];
        expect(executor.submit(() => 5).get()).toBe(5);
        expect(executor.submit({ call: () => "c" }).get()).toBe("c");
        expect(executor.submit({ run: () => void calls.push(1) }).get()).toBeNull();
        expect(executor.submit({ run: () => void calls.push(2) }, "q").get()).toBe("q");
        executor.execute(() => void calls.push(3));
        expect(calls).toEqual([1, 2, 3]);
        expect(await executor.submit(async () => 8).get()).toBe(8);
        const futures = executor.invokeAll([() => 1, { call: () => 2 }]);
        expect(futures.toArray().map((future) => future.get())).toEqual([1, 2]);
    });

    it("TheExceptionOfATaskIsTheCause", () => {
        const executor = Executors.newFixedThreadPool(1);
        const problem = new IllegalStateException("m");
        const failure = failureOf(
            executor.submit(() => {
                throw problem;
            }),
        );
        expect(failure.getCause()).toBe(problem);
        expect(failure.getMessage()).toBe(problem.toString());

        const engineError = new TypeError("t");
        const wrapped = failureOf(
            executor.submit(() => {
                throw engineError;
            }),
        ).getCause();
        expect(wrapped).toBeInstanceOf(RuntimeException);
        expect((wrapped as { cause?: unknown }).cause).toBe(engineError);
    });

    it("ExecuteReportsTheExceptionInTheErrorStream", () => {
        const print = vi.spyOn(System.err, "println").mockImplementation(() => {});
        Executors.newFixedThreadPool(1).execute(() => {
            throw new IllegalStateException("m2");
        });
        expect(print.mock.calls[0]![0]).toMatch(/^Exception in thread "pool-\d+-thread-1" IllegalStateException: m2$/);
    });

    it("AfterAShutdownTheTasksAreRejected", () => {
        const executor = Executors.newFixedThreadPool(1);
        const terminated: boolean[] = [];
        executor.execute(() => {
            executor.shutdown();
            terminated.push(executor.isTerminated());
        });
        terminated.push(executor.isTerminated());
        expect(terminated).toEqual([false, true]);
        expect(executor.isShutdown()).toBe(true);
        expect(executor.shutdownNow().isEmpty()).toBe(true);
        expect(() => executor.submit(() => 1)).toThrow(RejectedExecutionException);
        expect(() => executor.execute(() => {})).toThrow(
            /rejected from .*\[Terminated, pool size = 0, active threads = 0, queued tasks = 0, completed tasks = 1\]$/,
        );
    });

    it("ArgumentsAreChecked", () => {
        expect(() => Executors.newFixedThreadPool(0)).toThrow(IllegalArgumentException);
        expect(() => Executors.newFixedThreadPool(1, NOTHING)).toThrow(NullPointerException);
        const executor = Executors.newFixedThreadPool(1);
        expect(() => executor.submit(NOTHING)).toThrow(NullPointerException);
        expect(() => executor.execute(NOTHING)).toThrow(NullPointerException);
        expect(() => new FutureTask(NOTHING)).toThrow(NullPointerException);
    });

    it("FutureTaskRunsOnce", () => {
        let count = 0;
        const task = new FutureTask(() => ++count);
        expect(task.isDone()).toBe(false);
        // Java waits here
        expect(() => task.get()).toThrow(IllegalStateException);
        task.run();
        task.run();
        expect(task.get()).toBe(1);
        expect(task.cancel(true)).toBe(false);
        expect(task.isCancelled()).toBe(false);
        expect(task.toString()).toMatch(/^java\.util\.concurrent\.FutureTask@[0-9a-f]+\[Completed normally\]$/);
        expect(new FutureTask({ run: () => {} }, 4).toString()).toContain("[Not completed, task = ");
    });

    it("ACancelledTaskDoesNotRun", () => {
        let count = 0;
        const task = new FutureTask(() => ++count);
        expect(task.cancel(false)).toBe(true);
        expect(task.cancel(true)).toBe(false);
        task.run();
        expect(count).toBe(0);
        expect(task.isDone() && task.isCancelled()).toBe(true);
        expect(() => task.get()).toThrow(CancellationException);
    });

    it("ATaskCancelledWhileItRunsHasNoResult", () => {
        const task: FutureTask<number> = new FutureTask(() => {
            task.cancel(true);
            return 1;
        });
        task.run();
        expect(() => task.get()).toThrow(CancellationException);
    });

    it("ExecutionExceptionMessages", () => {
        expect(new ExecutionException().getMessage()).toBeUndefined();
        expect(new ExecutionException("k", new RuntimeException("c")).getMessage()).toBe("k");
    });
});
