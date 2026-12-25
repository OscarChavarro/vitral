import {
    type WorkerExecutionOptions,
    type WorkerExecutor,
    type WorkerRequest,
    type WorkerResponse,
    type WorkerTransferValue,
} from "./WorkerProtocol.js";

/**
 * A one-request-at-a-time executor over a browser Web Worker.  It deliberately
 * communicates only structured-clone values so the same request protocol can
 * be implemented by a standalone runtime without exposing browser state to
 * computation code.
 */
export class BrowserWorkerExecutor<
    TInput extends WorkerTransferValue,
    TResult extends WorkerTransferValue,
> implements WorkerExecutor<TInput, TResult> {
    private nextRequestId = 1;
    private activeRequest:
        | {
              readonly id: string;
              readonly resolve: (value: TResult) => void;
              readonly reject: (reason: unknown) => void;
              readonly abortListener?: () => void;
              readonly abortSignal?: AbortSignal;
              readonly onNotice?: (notice: WorkerTransferValue) => void;
          }
        | undefined;
    private terminated = false;

    public constructor(private readonly worker: Worker) {
        worker.addEventListener("message", this.onMessage);
        worker.addEventListener("error", this.onError);
        worker.addEventListener("messageerror", this.onMessageError);
    }

    /// BORROW: `optionsRef`: valid during the call
    public execute(input: TInput, optionsRef?: WorkerExecutionOptions): Promise<TResult> {
        if (this.terminated) return Promise.reject(new Error("This worker executor has been terminated"));
        if (this.activeRequest !== undefined) {
            return Promise.reject(new Error("This worker executor already has an active request"));
        }
        if (optionsRef?.signal?.aborted === true) {
            return Promise.reject(new DOMException("The operation was aborted", "AbortError"));
        }

        const id = globalThis.String(this.nextRequestId++);
        return new Promise<TResult>((resolve, reject) => {
            const abortListener = (): void => {
                this.post({ id, kind: "cancel" });
                this.finish(id, reject, new DOMException("The operation was aborted", "AbortError"));
            };
            this.activeRequest = {
                id,
                resolve,
                reject,
                ...(optionsRef?.signal === undefined ? {} : { abortListener, abortSignal: optionsRef.signal }),
                ...(optionsRef?.onNotice === undefined ? {} : { onNotice: optionsRef.onNotice }),
            };
            optionsRef?.signal?.addEventListener("abort", abortListener, { once: true });
            try {
                this.post({ id, kind: "run", payload: input }, optionsRef?.transfer);
            } catch (error) {
                this.finish(id, reject, error);
            }
        });
    }

    public terminate(): void {
        if (this.terminated) return;
        this.terminated = true;
        const active = this.activeRequest;
        if (active !== undefined) {
            this.finish(active.id, active.reject, new Error("Worker terminated"));
        }
        this.worker.removeEventListener("message", this.onMessage);
        this.worker.removeEventListener("error", this.onError);
        this.worker.removeEventListener("messageerror", this.onMessageError);
        this.worker.terminate();
    }

    private readonly onMessage = (event: MessageEvent<WorkerResponse<TResult>>): void => {
        /// BORROW: attribute `data`; valid while the program runs
        const responseRef = event.data;
        const active = this.activeRequest;
        if (active === undefined || responseRef === null || responseRef.id !== active.id) {
            return;
        }
        if (responseRef.ok === "notice") {
            active.onNotice?.(responseRef.value);
            return;
        }
        if (responseRef.ok) {
            this.finish(active.id, active.resolve, responseRef.value);
            return;
        }
        const error = new Error(responseRef.error.message);
        error.name = responseRef.error.name;
        if (responseRef.error.stack !== undefined) {
            error.stack = responseRef.error.stack;
        }
        this.finish(active.id, active.reject, error);
    };

    private readonly onError = (event: ErrorEvent): void => {
        const active = this.activeRequest;
        if (active !== undefined) {
            this.finish(active.id, active.reject, event.error ?? new Error(event.message));
        }
    };

    private readonly onMessageError = (): void => {
        const active = this.activeRequest;
        if (active !== undefined) {
            this.finish(
                active.id,
                active.reject,
                new Error("Worker returned a value that cannot be structured-cloned"),
            );
        }
    };

    /// BORROW: `requestRef`: valid during the call
    private post(requestRef: WorkerRequest<TInput>, transfer?: readonly Transferable[]): void {
        if (transfer === undefined) {
            this.worker.postMessage(requestRef);
            return;
        }
        this.worker.postMessage(requestRef, [...transfer]);
    }

    private finish<T>(id: string, complete: (value: T) => void, value: T): void {
        const active = this.activeRequest;
        if (active === undefined || active.id !== id) {
            return;
        }
        this.activeRequest = undefined;
        if (active.abortListener !== undefined && active.abortSignal !== undefined) {
            active.abortSignal.removeEventListener("abort", active.abortListener);
        }
        complete(value);
    }
}
