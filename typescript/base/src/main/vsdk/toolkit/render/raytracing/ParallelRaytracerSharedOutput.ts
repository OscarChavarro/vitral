import { ObjectGraphTransfer } from "../../../../java/concurrent/ObjectGraphTransfer.js";
import type { WorkerTransferValue } from "../../../../java/concurrent/WorkerProtocol.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { ZBuffer } from "../../media/image/ZBuffer.js";

/**
Words of the `bandControl` of a `ParallelRaytracer` in shared memory mode, an
`Int32Array` over a `SharedArrayBuffer` that the owner and every worker see:
  - `NEXT_BAND`: the next band to take (a `SharedCounter`); a worker takes
    bands until it reaches the number of bands.
  - `ROWS_DONE`: rows rendered so far, the progress the owner reads.
*/
export const ParallelRaytracerBandControl = {
    NEXT_BAND: 0,
    ROWS_DONE: 1,
    WORDS: 2,
} as const;

/**
Integers per band in the `bands` table of a shared memory request: `startX`,
`startY`, `width` and `height`.
*/
export const PARALLEL_RAYTRACER_BAND_FIELDS = 4;

/**
The image (and depth buffer) the workers of a `ParallelRaytracer` write in
place: objects over shared memory, carried to each worker as a small graph
whose arrays are the shared ones (main step 6 of the shared memory plan of
RenderPark). Bands never overlap, so each pixel has one writer.
*/
export interface ParallelRaytracerSharedOutput {
    readonly image: RGBImageUncompressed;
    readonly depth: ZBuffer | null;
}

/// OWN: object of this module, made on the first use; lives as long as the program
let transfer: ObjectGraphTransfer | null = null;

/// OWN (return): new object; the caller owns it
function outputTransfer(): ObjectGraphTransfer {
    if (transfer === null) {
        // As `SimpleSceneSnapshotTransfer`: the listeners, the control
        // specifications and the allocator are not carried
        transfer = new ObjectGraphTransfer(
            [RGBImageUncompressed, ZBuffer],
            new Set<string>(["entityListeners", "controlSpecifications", "arrayAllocatorRef"]),
        );
    }
    return transfer;
}

/**
@param outputRef image and depth buffer whose arrays are in shared memory
@return what `decodeParallelRaytracerSharedOutput` rebuilds in a worker
@throws Error when an array of the output is not in shared memory (it would
be copied, and the worker would write its copy)
*/
/// BORROW: `outputRef`: valid during the call
export function encodeParallelRaytracerSharedOutput(outputRef: ParallelRaytracerSharedOutput): WorkerTransferValue {
    return outputTransfer().encode({ image: outputRef.image, depth: outputRef.depth }, 1);
}

/**
@param descriptor what `encodeParallelRaytracerSharedOutput` gave
@return the image and depth buffer, over the owner's memory
*/
/// OWN (return): new object; the caller owns it
export function decodeParallelRaytracerSharedOutput(descriptor: WorkerTransferValue): ParallelRaytracerSharedOutput {
    const output = outputTransfer().decode(descriptor) as { image?: unknown; depth?: unknown } | null;
    if (
        output === null ||
        !(output.image instanceof RGBImageUncompressed) ||
        (output.depth !== null && !(output.depth instanceof ZBuffer))
    ) {
        throw new IllegalStateException("The shared output descriptor does not hold an image and a depth buffer");
    }
    return { image: output.image, depth: output.depth as ZBuffer | null };
}
