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
 * Worker entry module of the `ParallelHiddenLineRenderer` of the scene editor
 * (see `ProjectedLinesViewBuilder`): it rebuilds the solids, the bodies and
 * the camera the editor sends, and computes the hidden lines of the blocks of
 * edges it takes.
 */
const renderer = new ParallelHiddenLineBlockRenderer();

const handler = createWorkerMessageHandler<ParallelHiddenLineRequest, ParallelHiddenLineResult>(
  (request) => renderer.renderBlock(request),
  (response) => {
    self.postMessage(response);
  },
);

self.addEventListener('message', handler);
