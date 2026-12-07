/*
Deep module specifiers rather than the `@vitral/base` barrel: a worker that
pulls the whole barrel compiles every module in it, once per worker (see
`NodeWorkerRuntime`).
*/
import { ParallelHiddenLineBlockRenderer } from "@vitral/base/vsdk/toolkit/render/hiddenLine/ParallelHiddenLineBlockRenderer";
import type {
    ParallelHiddenLineRequest,
    ParallelHiddenLineResult,
} from "@vitral/base/vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer";
import { installNodeWorkerRuntime } from "../../../../java/concurrent/NodeWorkerRuntime.js";

/**
Entry module of the `node:worker_threads` workers of a
`ParallelHiddenLineRenderer` (see `createNodeParallelHiddenLineWorker`).
*/
const renderer = new ParallelHiddenLineBlockRenderer();

installNodeWorkerRuntime<ParallelHiddenLineRequest, ParallelHiddenLineResult>((request) =>
    renderer.renderBlock(request),
);
