/*
Deep module specifiers rather than the `@vitral/base` barrel: a worker that
pulls the whole barrel pays for compiling every module in it, once per worker
(see the tile worker of `ShadersExample`).
*/
import { createWorkerMessageHandler } from '@vitral/base/java/concurrent/WorkerProtocol';
import type {
  ParallelHiddenLineRequest,
  ParallelHiddenLineResult,
} from '@vitral/base/vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer';
import { ParallelHiddenLineBlockRenderer } from '@vitral/base/vsdk/toolkit/render/hiddenLine/ParallelHiddenLineBlockRenderer';

/**
 * Worker entry module of the `ParallelHiddenLineRenderer` of the example (see
 * `WebGLDebuggerRenderer`): it rebuilds the solid and the camera the example
 * sends, and computes the hidden lines of the blocks of edges it takes.
 */
const renderer = new ParallelHiddenLineBlockRenderer();

const handler = createWorkerMessageHandler<ParallelHiddenLineRequest, ParallelHiddenLineResult>(
  (request) => renderer.renderBlock(request),
  (response) => {
    self.postMessage(response);
  },
);

self.addEventListener('message', handler);
