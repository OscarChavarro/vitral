import type { WorkerExecutor } from "@vitral/base/java/concurrent/WorkerProtocol";
import type {
    ParallelHiddenLineRequest,
    ParallelHiddenLineResult,
} from "@vitral/base/vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer";
import { NodeWorkerExecutor } from "../../../../java/concurrent/NodeWorkerExecutor.js";

/**
A `ParallelHiddenLineWorkerFactory` for Node: each worker is a
`node:worker_threads` worker running `ParallelHiddenLineWorker`, i.e.
`new ParallelHiddenLineRenderer(createNodeParallelHiddenLineWorker)`.
*/
export function createNodeParallelHiddenLineWorker(): WorkerExecutor<
    ParallelHiddenLineRequest,
    ParallelHiddenLineResult
> {
    return new NodeWorkerExecutor<ParallelHiddenLineRequest, ParallelHiddenLineResult>(
        new URL("./ParallelHiddenLineWorker.js", import.meta.url),
    );
}
