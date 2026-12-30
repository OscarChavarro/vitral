//= References:                                                             =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisivility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =

import type { WorkerExecutor, WorkerTransferValue } from "../../../../java/concurrent/WorkerProtocol.js";
import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import { System } from "../../../../java/lang/System.js";
import type { Throwable } from "../../../../java/lang/Throwable.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { List } from "../../../../java/util/List.js";
import { Random } from "../../../../java/util/Random.js";
import { ConcurrentLinkedQueue } from "../../../../java/util/concurrent/ConcurrentLinkedQueue.js";
import type { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import type { PolyhedralBoundedSolid } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import {
    type PolyhedralBoundedSolidDescriptor,
    PolyhedralBoundedSolidTransfer,
} from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTransfer.js";
import type { SimpleBody } from "../../environment/scene/SimpleBody.js";
import type { Calligraphic2DBuffer } from "../../media/calligraphic/Calligraphic2DBuffer.js";
import type { Calligraphic3DBuffer } from "../../media/calligraphic/Calligraphic3DBuffer.js";
import { _AppelEdgeOutput, type _AppelRenderGeneration, HiddenLineRenderer } from "./HiddenLineRenderer.js";
import { ParallelHiddenLineTimings } from "./ParallelHiddenLineTimings.js";
import {
    appendHiddenLineLines,
    decodeHiddenLineDumps,
    encodeHiddenLineBodies,
    encodeHiddenLineCamera,
} from "./ParallelHiddenLineTransfer.js";

/**
What a worker needs to prepare the render generation of a call: the bodies
(placements, see `encodeHiddenLineBodies`), the index of the solid of each
one, the camera, and what the caller prepared.
*/
export interface ParallelHiddenLineFrame {
    readonly [key: string]: WorkerTransferValue;
    readonly bodies: WorkerTransferValue;
    /** Position, in the solids of the geometry version, of the solid of each body */
    readonly solidIndexes: Int32Array;
    readonly camera: WorkerTransferValue;
    readonly collectDiagnostics: boolean;
    readonly debugEdgeIndex: number;
    /** Edges the caller prepared, which the worker must prepare too */
    readonly numberOfEdges: number;
}

/** A block of edges, or the free lines, for a worker */
export interface ParallelHiddenLineRequest {
    readonly [key: string]: WorkerTransferValue;
    readonly geometryVersion: number;
    /**
    The descriptors of the solids (`PolyhedralBoundedSolidDescriptor`), sent
    only when the worker does not hold this geometry version; null otherwise
    */
    readonly geometry: WorkerTransferValue;
    readonly frameVersion: number;
    /** A `ParallelHiddenLineFrame`, sent with the first request of a call to each worker; null otherwise */
    readonly frame: WorkerTransferValue;
    /** Range [firstEdge, endEdge) of edges, in the order of the edge cache */
    readonly firstEdge: number;
    readonly endEdge: number;
    /**
    Free lines to process instead of edges: x0, y0, z0, x1, y1, z1 of each
    line of each set; null for a block of edges
    */
    readonly freeLines: Float64Array[] | null;
}

/** The lines of a block (x0, y0, x1, y1 of each one, in order) */
export interface ParallelHiddenLineResult {
    readonly [key: string]: WorkerTransferValue;
    readonly visibleContourLines: Float64Array;
    readonly visibleNonContourLines: Float64Array;
    readonly hiddenLines: Float64Array;
    /** Diagnostics of the edges of the block (see `encodeHiddenLineDumps`), or null */
    readonly edgeDumps: WorkerTransferValue;
    /** Messages of `HiddenLineRenderer.debugEdgeIndex`, in order */
    readonly debugMessages: string[];
    /** Visible and hidden parts of each set of free lines, for a free lines request */
    readonly visibleFreeLines: Float64Array[] | null;
    readonly hiddenFreeLines: Float64Array[] | null;
    /** Time the worker took */
    readonly nanoseconds: number;
}

/** Creates one worker; the platform decides how (Web Worker, Node worker...). */
export type ParallelHiddenLineWorkerFactory = () => WorkerExecutor<ParallelHiddenLineRequest, ParallelHiddenLineResult>;

type HiddenLineWorker = WorkerExecutor<ParallelHiddenLineRequest, ParallelHiddenLineResult>;

/** The task of the free lines in the queue of a call */
const FREE_LINES_TASK = -1;

/**
TypeScript counterpart of Java's
`vsdk.toolkit.render.hiddenLine.ParallelHiddenLineRenderer`: hidden line
rendering by the algorithm of [APPE1967], as `HiddenLineRenderer`, with
several workers. Its results are the same lines, in the same order, with the
same values, and the same diagnostics.

As in Java, once a rendering is prepared its edges are independent, so the
ordered edge cache is cut in contiguous blocks; the workers take the next
pending block when they finish one, each block is processed into buffers of
its own, and the caller appends the blocks, in their order, to its buffers.
Scenes with a body whose geometry is not a `PolyhedralBoundedSolid` (i.e. a
`Box`), scenes too small to be worth dividing, and renderers without a worker
factory are processed on the caller's thread, with the same code.

Differences forced by the platform, where threads are workers without a
shared heap and without a blocking join:
  - The workers come from a `ParallelHiddenLineWorkerFactory`, since
    `@vitral/base` does not know which platform it runs on. Each worker module
    installs a `ParallelHiddenLineBlockRenderer`.
  - Workers can not read the caller's solids, so each one rebuilds them: the
    solids travel as `PolyhedralBoundedSolidDescriptor`s, once per worker and
    geometry version (a new version starts when a solid of the scene encodes
    differently: its topology or a vertex changed), and the bodies and the
    camera once per worker and call. Each worker prepares the generation,
    with the visibility-query caches of its solids, as the caller does.
  - The calls answer promises where Java blocks. The caller's solids are not
    queried while the workers run (they query their own copies), so they may
    be edited during a call: the call renders the solids as they were when
    it began. The calls of one renderer run one after the other (Java runs
    concurrent calls at the same time).
  - Free lines are one more task, taken by a worker along with the blocks
    (Java processes them on the caller's thread after the blocks).
  - Java's interruption of the caller is an `AbortSignal` here: an aborted
    call stops taking blocks and fails once its running blocks end.

A failure of any block stops the pending ones; the call waits for the
running ones and throws `IllegalStateException`, leaving the caller's
buffers as they were. The workers are created once and reused by every call,
so it suits interactive use; `dispose` stops them.
*/
export class ParallelHiddenLineRenderer {
    /** Blocks per thread: more blocks balance the load better */
    private static readonly BLOCKS_PER_THREAD = 8;
    /**
    Fewer edges per block do not pay for their scheduling. Unlike Java's 16,
    a worker prepares the generation of each frame again and compiles the
    kernel on its own, so its blocks are larger: measured with Node workers on
    72 processors (rotated kurlanderBowl, 3396 edges, and a 64x32 sphere,
    4032 edges), 128 edges per block beat 32 by 29% and 16%, and the fewer
    workers they need halve the peak memory (4.6 GB instead of 8.7 GB).
    */
    private static readonly MINIMUM_EDGES_PER_BLOCK = 128;

    private readonly numberOfThreads: number;
    private workers: HiddenLineWorker[] | null = null;
    /** Edges per block, or 0 to choose them from the scene */
    private edgesPerBlock = 0;
    /** 0 to take the blocks in their order, otherwise the seed of a random order */
    private schedulingSeed = 0;
    private lastTimings: ParallelHiddenLineTimings = new ParallelHiddenLineTimings();
    /** The calls, one after the other */
    private pendingCalls: Promise<void> = Promise.resolve();

    /** Descriptors of the solids of the current geometry version */
    /// OWN: descriptors of the last geometry version; released when a new version replaces them
    private versionDescriptors: PolyhedralBoundedSolidDescriptor[] = [];
    private geometryVersion = 0;
    private frameVersion = 0;
    /** Geometry and frame version each worker holds (-1: none) */
    private workerGeometryVersions: number[] = [];
    private workerFrameVersions: number[] = [];

    /**
    @param workerFactory creates each of the workers, or null to process
    every call on the caller's thread
    @param numberOfThreads number of workers to render with (at least 1); by
    default, one per available processor
    */
    public constructor(
        private readonly workerFactory: ParallelHiddenLineWorkerFactory | null,
        numberOfThreads: number = ParallelHiddenLineRenderer.availableProcessors(),
    ) {
        if (!Number.isInteger(numberOfThreads) || numberOfThreads <= 0) {
            throw new IllegalArgumentException("numberOfThreads must be > 0");
        }
        this.numberOfThreads = numberOfThreads;
    }

    /**
    @return the number of processors the platform reports (`hardwareConcurrency`,
    available both in browsers and in Node), or 1 if it reports none
    */
    public static availableProcessors(): number {
        const count: number | undefined = typeof navigator !== "undefined" ? navigator.hardwareConcurrency : undefined;
        return count !== undefined && count > 0 ? count : 1;
    }

    /** @return number of workers used to render */
    public getNumberOfThreads(): number {
        return this.numberOfThreads;
    }

    /**
    Selects how many edges each block has.
    @param edgesPerBlock edges per block (a block of 1 edge processes the
    edges one by one), or 0 (the default) to choose them from the size of
    the scene and the number of threads
    */
    public setEdgesPerBlock(edgesPerBlock: number): void {
        if (!Number.isInteger(edgesPerBlock) || edgesPerBlock < 0) {
            throw new IllegalArgumentException("edgesPerBlock must be >= 0");
        }
        this.edgesPerBlock = edgesPerBlock;
    }

    /** @return edges per block, or 0 if chosen from the scene */
    public getEdgesPerBlock(): number {
        return this.edgesPerBlock;
    }

    /**
    Selects the order in which the workers take the blocks. The results are
    the same in any order (the blocks are always appended in their own
    order); a random order checks it.
    @param seed 0 (the default) to take the blocks in their order, any other
    value for a random order generated from it
    */
    public setSchedulingSeed(seed: number): void {
        this.schedulingSeed = seed;
    }

    /** @return the seed of the order of the blocks, 0 for their order */
    public getSchedulingSeed(): number {
        return this.schedulingSeed;
    }

    /** @return times and sizes of the last call */
    public getLastTimings(): ParallelHiddenLineTimings {
        return this.lastTimings;
    }

    /**
    Stops the workers; a running call fails once its running blocks end. The
    next call creates them again.
    */
    public dispose(): void {
        const workers: HiddenLineWorker[] | null = this.workers;
        this.workers = null;
        this.workerGeometryVersions = [];
        this.workerFrameVersions = [];
        if (workers !== null) {
            /// BORROW: element of `workers`; valid in this function
            for (const workerRef of workers) {
                workerRef.terminate();
            }
        }
    }

    /**
    As `HiddenLineRenderer.executeAppelAlgorithm`: generates the three sets
    of lines of the bodies as seen by the camera, appended to the given
    buffers, resolving when they are complete.
    @param signal aborts the call (TypeScript: Java interrupts the thread)
    */
    /// BORROW: `inCameraRef`: kept in attribute `inCameraRef`
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef`
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef`
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef`
    public executeAppelAlgorithm(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        signal?: AbortSignal | null,
    ): Promise<void>;
    /**
    As `HiddenLineRenderer.executeAppelAlgorithm` with free lines: lines that
    are not edges of the solids, hidden by them.
    @param signal aborts the call (TypeScript: Java interrupts the thread)
    */
    /// BORROW: `inCameraRef`: kept in attribute `inCameraRef`
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef`
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef`
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef`
    public executeAppelAlgorithm(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        inFreeLineSets: List<Calligraphic3DBuffer>,
        outVisibleFreeLineSets: List<Calligraphic2DBuffer>,
        outHiddenFreeLineSets: List<Calligraphic2DBuffer>,
        signal?: AbortSignal | null,
    ): Promise<void>;
    public async executeAppelAlgorithm(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        freeLinesOrSignal?: List<Calligraphic3DBuffer> | AbortSignal | null,
        outVisibleFreeLineSets?: List<Calligraphic2DBuffer>,
        outHiddenFreeLineSets?: List<Calligraphic2DBuffer>,
        signal?: AbortSignal | null,
    ): Promise<void> {
        const withFreeLines: boolean = outVisibleFreeLineSets !== undefined;
        await this.execute(
            inSimpleBodyArray,
            inCameraRef,
            outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef,
            outHiddenLineSetRef,
            false,
            new HiddenLineRenderer.AppelAlgorithmDump(),
            withFreeLines ? (freeLinesOrSignal as List<Calligraphic3DBuffer>) : null,
            withFreeLines ? outVisibleFreeLineSets! : null,
            withFreeLines ? outHiddenFreeLineSets! : null,
            (withFreeLines ? signal : (freeLinesOrSignal as AbortSignal | null | undefined)) ?? null,
        );
    }

    /**
    As `HiddenLineRenderer.executeAppelAlgorithmWithDiagnostics`.
    @param signal aborts the call (TypeScript: Java interrupts the thread)
    @return the diagnostics of every edge, in the order of the serial renderer
    */
    /// BORROW: `inCameraRef`: kept in attribute `inCameraRef`
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef`
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef`
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef`
    public async executeAppelAlgorithmWithDiagnostics(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        signal?: AbortSignal | null,
    ): Promise<HiddenLineRenderer.AppelAlgorithmDump> {
        const dump = new HiddenLineRenderer.AppelAlgorithmDump();
        await this.execute(
            inSimpleBodyArray,
            inCameraRef,
            outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef,
            outHiddenLineSetRef,
            true,
            dump,
            null,
            null,
            null,
            signal ?? null,
        );
        return dump;
    }

    /** Runs a call after the previous ones */
    /// BORROW: `inCameraRef`: kept in attribute `inCameraRef`
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef`
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef`
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef`
    /// BORROW: `inFreeLineSetsRef`, `outVisibleFreeLineSetsRef`, `outHiddenFreeLineSetsRef`: valid during the call
    private execute(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        collectDiagnostics: boolean,
        outDump: HiddenLineRenderer.AppelAlgorithmDump,
        inFreeLineSetsRef: List<Calligraphic3DBuffer> | null,
        outVisibleFreeLineSetsRef: List<Calligraphic2DBuffer> | null,
        outHiddenFreeLineSetsRef: List<Calligraphic2DBuffer> | null,
        signal: AbortSignal | null,
    ): Promise<void> {
        const run = (): Promise<void> =>
            this.executeNow(
                inSimpleBodyArray,
                inCameraRef,
                outVisibleContourLineSetRef,
                outVisibleNonContourLineSetRef,
                outHiddenLineSetRef,
                collectDiagnostics,
                outDump,
                inFreeLineSetsRef,
                outVisibleFreeLineSetsRef,
                outHiddenFreeLineSetsRef,
                signal,
            );
        const call: Promise<void> = this.pendingCalls.then(run, run);
        this.pendingCalls = call.then(
            () => undefined,
            () => undefined,
        );
        return call;
    }

    /// BORROW: `inCameraRef`, `outVisibleContourLineSetRef`, `outVisibleNonContourLineSetRef`, `outHiddenLineSetRef`:
    /// valid during the call
    private async executeNow(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        collectDiagnostics: boolean,
        outDump: HiddenLineRenderer.AppelAlgorithmDump,
        inFreeLineSets: List<Calligraphic3DBuffer> | null,
        outVisibleFreeLineSets: List<Calligraphic2DBuffer> | null,
        outHiddenFreeLineSets: List<Calligraphic2DBuffer> | null,
        signal: AbortSignal | null,
    ): Promise<void> {
        //- 1. Validate input -------------------------------------------------
        if (
            inSimpleBodyArray === null ||
            inCameraRef === null ||
            outVisibleContourLineSetRef === null ||
            outVisibleNonContourLineSetRef === null ||
            outHiddenLineSetRef === null
        ) {
            throw new IllegalArgumentException("Null bodies, camera or output buffers");
        }
        if (signal !== null && signal.aborted) {
            throw new IllegalStateException("Parallel hidden line rendering was cancelled");
        }
        const startTime: number = System.nanoTime();
        const callTimings = new ParallelHiddenLineTimings();

        try {
            //- 2. Prepare the generation (no copy of the camera: as in Java,
            //     it is frozen until the call returns) -------------------------
            const generation: _AppelRenderGeneration = HiddenLineRenderer.prepareGeneration(
                inSimpleBodyArray,
                inCameraRef,
                collectDiagnostics,
            );
            const numberOfEdges: number = generation.getCache().size();
            callTimings.setNumberOfEdges(numberOfEdges);

            //- 3. Divide the ordered edge cache in contiguous blocks ---------
            let blockSize: number = this.edgesPerBlock;
            if (blockSize <= 0) {
                const blocks: number = this.numberOfThreads * ParallelHiddenLineRenderer.BLOCKS_PER_THREAD;
                blockSize = Math.max(
                    Math.ceil(numberOfEdges / blocks),
                    ParallelHiddenLineRenderer.MINIMUM_EDGES_PER_BLOCK,
                );
            }
            const numberOfBlocks: number = Math.ceil(numberOfEdges / blockSize);

            if (!generation.isOnlyPolyhedralBoundedSolids() || numberOfBlocks < 2 || this.workerFactory === null) {
                // Mixed geometry, a small scene or no workers: here
                this.processInline(
                    generation,
                    outVisibleContourLineSetRef,
                    outVisibleNonContourLineSetRef,
                    outHiddenLineSetRef,
                    outDump,
                    inFreeLineSets,
                    outVisibleFreeLineSets,
                    outHiddenFreeLineSets,
                    startTime,
                    callTimings,
                );
            } else {
                callTimings.setPreparationNanoseconds(System.nanoTime() - startTime);
                await this.processBlocks(
                    generation,
                    blockSize,
                    numberOfBlocks,
                    outVisibleContourLineSetRef,
                    outVisibleNonContourLineSetRef,
                    outHiddenLineSetRef,
                    outDump,
                    inFreeLineSets,
                    outVisibleFreeLineSets,
                    outHiddenFreeLineSets,
                    signal,
                    callTimings,
                );
            }
        } finally {
            callTimings.setTotalNanoseconds(System.nanoTime() - startTime);
            this.lastTimings = callTimings;
        }
    }

    /** As Java does for mixed geometry and small scenes: the serial steps, here */
    /// BORROW: `outVisibleContourLineSetRef`, `outVisibleNonContourLineSetRef`, `outHiddenLineSetRef`: valid during the
    /// call
    private processInline(
        generation: _AppelRenderGeneration,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        outDump: HiddenLineRenderer.AppelAlgorithmDump,
        inFreeLineSets: List<Calligraphic3DBuffer> | null,
        outVisibleFreeLineSets: List<Calligraphic2DBuffer> | null,
        outHiddenFreeLineSets: List<Calligraphic2DBuffer> | null,
        startTime: number,
        callTimings: ParallelHiddenLineTimings,
    ): void {
        const querySolids: ArrayList<PolyhedralBoundedSolid> = HiddenLineRenderer.beginVisibilityQueries(
            generation,
            generation,
        );
        try {
            const preparedTime: number = System.nanoTime();
            callTimings.setPreparationNanoseconds(preparedTime - startTime);
            const output = new _AppelEdgeOutput(
                outVisibleContourLineSetRef,
                outVisibleNonContourLineSetRef,
                outHiddenLineSetRef,
            );
            output.setEdgeDumps(generation.isCollectDiagnostics() ? outDump.getEdges() : null);
            HiddenLineRenderer.processEdgeRange(generation, 0, generation.getCache().size(), output);
            callTimings.setEdgeProcessingNanoseconds(System.nanoTime() - preparedTime);
            if (inFreeLineSets !== null) {
                const freeStart: number = System.nanoTime();
                HiddenLineRenderer.processFreeLineSets(
                    generation,
                    inFreeLineSets,
                    outVisibleFreeLineSets!,
                    outHiddenFreeLineSets!,
                );
                callTimings.setFreeLinesNanoseconds(System.nanoTime() - freeStart);
            }
        } finally {
            HiddenLineRenderer.endVisibilityQueries(querySolids, generation);
        }
    }

    private getWorkers(): HiddenLineWorker[] {
        if (this.workers === null) {
            this.workers = [];
            this.workerGeometryVersions = [];
            this.workerFrameVersions = [];
            for (let i = 0; i < this.numberOfThreads; i++) {
                this.workers.push(this.workerFactory!());
                this.workerGeometryVersions.push(-1);
                this.workerFrameVersions.push(-1);
            }
        }
        return this.workers;
    }

    /**
    Encodes the solids of the generation, starting a new geometry version if
    they are not the ones the workers hold.
    @return position of the solid of each body in the solids of the version
    */
    private updateGeometryVersion(generation: _AppelRenderGeneration): Int32Array {
        const solids: PolyhedralBoundedSolid[] = [];
        const indexOfSolid: Map<PolyhedralBoundedSolid, number> = new Map<PolyhedralBoundedSolid, number>();
        const solidIndexes = new Int32Array(generation.getSolids().size());

        for (let i = 0; i < generation.getBreps().size(); i++) {
            /// BORROW: element of `generation.getBreps()`; valid in this function
            const solidRef: PolyhedralBoundedSolid = generation.getBreps().get(i);
            let index: number | undefined = indexOfSolid.get(solidRef);
            if (index === undefined) {
                index = solids.length;
                indexOfSolid.set(solidRef, index);
                solids.push(solidRef);
            }
            solidIndexes[i] = index;
        }
        const descriptors: PolyhedralBoundedSolidDescriptor[] = solids.map((solid) =>
            PolyhedralBoundedSolidTransfer.encode(solid),
        );
        let same: boolean = descriptors.length === this.versionDescriptors.length;
        for (let i = 0; same && i < descriptors.length; i++) {
            same = PolyhedralBoundedSolidTransfer.sameDescriptor(descriptors[i]!, this.versionDescriptors[i]!);
        }
        if (!same) {
            this.geometryVersion++;
            this.versionDescriptors = descriptors;
        }
        return solidIndexes;
    }

    /// BORROW: `outVisibleContourLineSetRef`, `outVisibleNonContourLineSetRef`, `outHiddenLineSetRef`: valid during the
    /// call
    private async processBlocks(
        generation: _AppelRenderGeneration,
        blockSize: number,
        numberOfBlocks: number,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        outDump: HiddenLineRenderer.AppelAlgorithmDump,
        inFreeLineSets: List<Calligraphic3DBuffer> | null,
        outVisibleFreeLineSets: List<Calligraphic2DBuffer> | null,
        outHiddenFreeLineSets: List<Calligraphic2DBuffer> | null,
        signal: AbortSignal | null,
        callTimings: ParallelHiddenLineTimings,
    ): Promise<void> {
        //- What the workers rebuild ------------------------------------------
        const transferStart: number = System.nanoTime();
        const solidIndexes: Int32Array = this.updateGeometryVersion(generation);
        const bodies: SimpleBody[] = [];
        for (let i = 0; i < generation.getSolids().size(); i++) {
            bodies.push(generation.getSolids().get(i));
        }
        /// OWN: handed to a new record
        const frame: ParallelHiddenLineFrame = {
            bodies: encodeHiddenLineBodies(bodies),
            solidIndexes,
            camera: encodeHiddenLineCamera(generation.getCamera()),
            collectDiagnostics: generation.isCollectDiagnostics(),
            debugEdgeIndex: generation.getDebugEdgeIndex(),
            numberOfEdges: generation.getCache().size(),
        };
        this.frameVersion++;
        const geometryVersion: number = this.geometryVersion;
        const frameVersion: number = this.frameVersion;
        const geometry: WorkerTransferValue = this.versionDescriptors as unknown as WorkerTransferValue;
        const freeLines: Float64Array[] | null =
            inFreeLineSets === null ? null : ParallelHiddenLineRenderer.packFreeLines(inFreeLineSets);
        callTimings.setTransferNanoseconds(System.nanoTime() - transferStart);

        //- 4. Schedule the blocks on the pool --------------------------------
        const order: number[] = [];
        for (let i = 0; i < numberOfBlocks; i++) {
            order.push(i);
        }
        if (this.schedulingSeed !== 0) {
            const random = new Random(this.schedulingSeed);
            for (let i = numberOfBlocks - 1; i > 0; i--) {
                const j: number = random.nextInt(i + 1);
                const swap: number = order[i]!;
                order[i] = order[j]!;
                order[j] = swap;
            }
        }
        if (freeLines !== null) {
            // First, so that it runs along with the blocks
            order.unshift(FREE_LINES_TASK);
        }
        /// OWN: released at the end of this function
        const pendingTasks = new ConcurrentLinkedQueue<number>(order);
        const results: (ParallelHiddenLineResult | null)[] = new Array<ParallelHiddenLineResult | null>(
            numberOfBlocks,
        ).fill(null);
        // Written by the workers' loops: not narrowed as locals would be
        const state: { freeLines: ParallelHiddenLineResult | null; failed: boolean; failure: unknown } = {
            freeLines: null,
            failed: false,
            failure: null,
        };
        const workers: HiddenLineWorker[] = this.getWorkers();
        const numberOfWorkers: number = Math.min(this.numberOfThreads, order.length);
        const edgesStart: number = System.nanoTime();

        const drain = async (workerIndex: number): Promise<void> => {
            /// BORROW: element of `workers`; valid in this function
            const workerRef: HiddenLineWorker = workers[workerIndex]!;
            let task: number | undefined;
            while (!state.failed && (task = pendingTasks.poll()) !== undefined) {
                const sendGeometry: boolean = this.workerGeometryVersions[workerIndex] !== geometryVersion;
                const sendFrame: boolean = sendGeometry || this.workerFrameVersions[workerIndex] !== frameVersion;
                const firstEdge: number = task === FREE_LINES_TASK ? 0 : task * blockSize;
                const endEdge: number =
                    task === FREE_LINES_TASK ? 0 : Math.min(firstEdge + blockSize, generation.getCache().size());
                try {
                    /// BORROW: result of `WorkerExecutor.execute`; valid in this function
                    const resultRef: ParallelHiddenLineResult = await workerRef.execute(
                        {
                            geometryVersion,
                            geometry: sendGeometry ? geometry : null,
                            frameVersion,
                            frame: sendFrame ? frame : null,
                            firstEdge,
                            endEdge,
                            freeLines: task === FREE_LINES_TASK ? freeLines : null,
                        },
                        signal === null ? undefined : { signal },
                    );
                    if (this.workers === workers) {
                        this.workerGeometryVersions[workerIndex] = geometryVersion;
                        this.workerFrameVersions[workerIndex] = frameVersion;
                    }
                    if (task === FREE_LINES_TASK) {
                        state.freeLines = resultRef;
                    } else {
                        results[task] = resultRef;
                    }
                } catch (error: unknown) {
                    // The worker may hold anything now: send it all again
                    if (this.workers === workers) {
                        this.workerGeometryVersions[workerIndex] = -1;
                        this.workerFrameVersions[workerIndex] = -1;
                    }
                    if (!state.failed) {
                        state.failed = true;
                        state.failure = error;
                    }
                }
            }
        };
        const drains: Promise<void>[] = [];
        for (let i = 0; i < numberOfWorkers; i++) {
            drains.push(drain(i));
        }
        // Wait for every worker, even after a failure
        await Promise.all(drains);
        callTimings.setEdgeProcessingNanoseconds(System.nanoTime() - edgesStart);
        callTimings.setNumberOfBlocks(numberOfBlocks);
        callTimings.setNumberOfWorkers(numberOfWorkers);

        if (signal !== null && signal.aborted) {
            throw new IllegalStateException("Parallel hidden line rendering was cancelled");
        }
        if (state.failed) {
            const failure: unknown = state.failure;
            const message: string = failure instanceof Error ? failure.message : globalThis.String(failure);
            throw new IllegalStateException(
                "Parallel hidden line rendering failed: " + message,
                failure instanceof Error ? (failure as Throwable) : undefined,
            );
        }
        if (results.some((result) => result === null) || (freeLines !== null && state.freeLines === null)) {
            throw new IllegalStateException("Parallel hidden line rendering finished with pending blocks");
        }

        //- 6. Merge the blocks in their order --------------------------------
        const mergeStart: number = System.nanoTime();
        for (let i = 0; i < numberOfBlocks; i++) {
            /// BORROW: element of `results`; valid in this function
            const blockRef: ParallelHiddenLineResult = results[i]!;
            appendHiddenLineLines(outVisibleContourLineSetRef, blockRef.visibleContourLines);
            appendHiddenLineLines(outVisibleNonContourLineSetRef, blockRef.visibleNonContourLines);
            appendHiddenLineLines(outHiddenLineSetRef, blockRef.hiddenLines);
            if (generation.isCollectDiagnostics() && blockRef.edgeDumps !== null) {
                const dumps: ArrayList<HiddenLineRenderer.AppelEdgeDump> = decodeHiddenLineDumps(blockRef.edgeDumps);
                for (let j = 0; j < dumps.size(); j++) {
                    outDump.getEdges().add(dumps.get(j));
                }
            }
            for (const message of blockRef.debugMessages) {
                console.log(message);
            }
        }
        if (state.freeLines !== null) {
            /// BORROW: attribute `freeLines`; valid in this function
            const freeRef: ParallelHiddenLineResult = state.freeLines;
            for (let i = 0; i < freeRef.visibleFreeLines!.length; i++) {
                appendHiddenLineLines(outVisibleFreeLineSets!.get(i), freeRef.visibleFreeLines![i]!);
                appendHiddenLineLines(outHiddenFreeLineSets!.get(i), freeRef.hiddenFreeLines![i]!);
            }
            callTimings.setFreeLinesNanoseconds(freeRef.nanoseconds);
        }
        callTimings.setMergeNanoseconds(System.nanoTime() - mergeStart);
    }

    /** @return x0, y0, z0, x1, y1, z1 of each line of each set */
    private static packFreeLines(inFreeLineSets: List<Calligraphic3DBuffer>): Float64Array[] {
        const packed: Float64Array[] = [];
        for (let i = 0; i < inFreeLineSets.size(); i++) {
            /// BORROW: element of `inFreeLineSets`; valid in this function
            const linesRef: Calligraphic3DBuffer = inFreeLineSets.get(i);
            const values = new Float64Array(6 * linesRef.getNumLines());
            for (let j = 0; j < linesRef.getNumLines(); j++) {
                const ends: Vector3Dd[] = linesRef.get3DLine(j);
                values[6 * j] = ends[0]!.x();
                values[6 * j + 1] = ends[0]!.y();
                values[6 * j + 2] = ends[0]!.z();
                values[6 * j + 3] = ends[1]!.x();
                values[6 * j + 4] = ends[1]!.y();
                values[6 * j + 5] = ends[1]!.z();
            }
            packed.push(values);
        }
        return packed;
    }
}
