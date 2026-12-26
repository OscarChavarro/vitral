/**
Emulation of `java.util.concurrent.Future`: the result of a task.

JavaScript can not stop a thread until another one ends the task, so `get`
never waits: it gives the result of a task that ended, and throws when the task
did not run yet.
*/
export interface Future<T> {
    /**
    @param mayInterruptIfRunning without effect: nothing runs at the same time
    @return false when the task had already ended or been cancelled
    */
    cancel(mayInterruptIfRunning: boolean): boolean;
    isCancelled(): boolean;
    /** @return true when the task ended: with a result, with an exception or cancelled */
    isDone(): boolean;
    /**
    @throws ExecutionException when the task threw an exception
    @throws CancellationException when the task was cancelled
    @throws IllegalStateException when the task did not end, where Java would wait
    */
    get(): T;
}
