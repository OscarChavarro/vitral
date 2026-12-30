import { SharedBarrier } from "../../../../../../java/concurrent/SharedBarrier.js";
import { SharedCondition } from "../../../../../../java/concurrent/SharedCondition.js";
import { SharedCounter } from "../../../../../../java/concurrent/SharedCounter.js";
import { SharedLock } from "../../../../../../java/concurrent/SharedLock.js";
import { SharedMemorySupport } from "../../../../../../java/concurrent/SharedMemorySupport.js";
import type { WorkerExecutor, WorkerTransferValue } from "../../../../../../java/concurrent/WorkerProtocol.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import { SharedArrayAllocator } from "../../../../common/memoryManagement/SharedArrayAllocator.js";
import { SharedRegion } from "../../../../common/memoryManagement/SharedRegion.js";
import type { RenderRayStatistics } from "../../../../mathCore/statistics/RenderRayStatistics.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinElementTable, type GalerkinElementTableColumns } from "../hierarchicalModel/GalerkinElementTable.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinLinkListTable, GalerkinLinkListTableChunk } from "../hierarchicalModel/GalerkinLinkListTable.js";
import { GalerkinLinkTable, type GalerkinLinkTableColumns } from "../hierarchicalModel/GalerkinLinkTable.js";
import type { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import type { RefinementWorkerInputData, RefinementWorkerSetup } from "./RefinementWorkerInput.js";

/**
The channel of the table layouts of a parallel Jacobi solve, between the
main thread and every worker; the platform makes it (see
RefinementWorkers.setLayoutChannelFactory). A worker waits in Atomics.wait
and runs no event loop, so receive is synchronous.
*/
export interface RefinementLayoutChannel {
    postMessage(message: unknown): void;
    /** The next message of the channel, or undefined when none arrived yet */
    receive(): unknown;
    close(): void;
}

/**
Makes the layout channel of the given name; the main thread and every worker
make the one of the same name, which is unique in the program
*/
export type RefinementLayoutChannelFactory = (name: string) => RefinementLayoutChannel;

/**
What the main thread sends to start one parallel Jacobi worker (see
RefinementWorkers): its worker number, the shared memory of the iterations,
and the name of the channel of the table layouts
*/
export interface RefinementWorkerRequest {
    readonly worker: number;
    readonly threads: number;
    readonly channel: string;
    readonly control: Int32Array;
    readonly values: Float64Array;
    readonly records: Float64Array[];
    readonly itemRows: Int32Array;
    readonly itemResults: Int32Array;
    readonly forkTable: Int32Array;
    readonly forkData: Float64Array;
    readonly pendingTasks: Int32Array;
    readonly [key: string]: WorkerTransferValue;
}

/**
Makes a worker's Galerkin state from the input of the first layout, over the
attached tables
*/
export type RefinementWorkerInitializer = (
    input: RefinementWorkerInputData,
    elements: GalerkinElementTable,
    links: GalerkinLinkTable,
    lists: GalerkinLinkListTable,
) => RefinementWorkerSetup;

/** Creates one worker; the application decides how (a Node worker module) */
export type RefinementWorkerFactory = () => WorkerExecutor<RefinementWorkerRequest, null>;

/**
What the main thread publishes, at the start of an iteration, of its shared
tables: the chunks the workers did not attach yet (views of the
SharedArrayBuffers of the SharedRegion, which the structured clone of the
message shares) and the number of element rows; the first one also carries
the input of the workers (the description of the host's visibility query,
the options and tables of the state, the bindings of the elements of the
initialization)
*/
interface RefinementLayout {
    readonly sequence: number;
    readonly input: RefinementWorkerInputData | null;
    readonly coefficientsPerElement: number;
    readonly coefficientsPerLink: number;
    readonly numberOfElements: number;
    readonly elementChunks: Array<{ readonly index: number; readonly columns: GalerkinElementTableColumns }>;
    readonly linkChunks: Array<{ readonly index: number; readonly columns: GalerkinLinkTableColumns }>;
    readonly listChunks: Array<{ readonly index: number; readonly columns: GalerkinLinkListTableChunk }>;
    readonly segmentChunks: Array<{ readonly segmentClass: number; readonly index: number; readonly rows: Int32Array }>;
}

/**
The threads of the parallel Jacobi iterations over the shared Galerkin state
(step 11.2 of `doc/typeScriptSharedMemoryAllocationPlan.md`). TypeScript
adaptation, without C++ counterpart (C++ threads share one heap).

The main thread owns the Galerkin state: its element, link and link list
tables live in a SharedRegion (prepareAllocator, from the first element on).
The workers are started at the first parallel Jacobi iteration and run
nothing of the program (step 10): with the first table layout they receive
the options, face and geometry tables of the state and the description of
the host's visibility query (RefinementWorkerInput), rebuild from them the
state and, through the host's restorer, the visibility query the refinement
reads, attach the main thread's tables and make handles for the elements of
the initialization (serve). From then on they take part in the refinement
phase of every iteration, and in nothing else.

An iteration (refineInteractionsInParallel):
1. The main thread collects the items (the links of the element lists, in
   the serial order) into the shared item rows, the refinement thresholds
   into the shared values, and publishes the table chunks that are new since
   the last iteration on the layout channel; the workers attach them.
2. Every thread (the main one is worker 0) takes items from the SharedCounter
   of the control words, refines them reading the frozen shared state, and
   writes only its own RefinementRecord. Sub-elements are made in a scratch
   table of the thread (GalerkinElement.UNCOMMITTED), work links in a scratch
   link table: nothing shared is written.
3. After the barrier, only the main thread commits the records in the serial
   order: subdivisions (reserve(4)), new links, destruction and compaction of
   the refined links, then light transport. So the element numbers and ids,
   the lists and every floating point sum are those of the serial run.
4. The workers forget their scratch, and the handles they made on demand
   (GalerkinElementTable.forgetTransientHandles), and wait for the next
   iteration.

The table layout goes through a RefinementLayoutChannel that the platform
makes (for Node, a BroadcastChannel received synchronously with
receiveMessageOnPort); the other shared memory is given once, in the request.
*/
export class RefinementWorkers {
    // Words of the control array
    public static readonly LOCK = 0;
    public static readonly CONDITION = 1;
    public static readonly NEXT_ITEM = 2;
    public static readonly PENDING_COUNT = 3;
    public static readonly RUNNING = 4;
    public static readonly FAILED = 5;
    public static readonly FORK_COUNT = 6;
    public static readonly FORK_DATA_SIZE = 7;
    private static readonly BARRIER_COUNT = 8;
    private static readonly BARRIER_GENERATION = 9;
    private static readonly NUMBER_OF_ITEMS = 10;
    private static readonly PARENT_ELEMENT = 11;
    private static readonly LAYOUT_SEQUENCE = 12;
    private static readonly HEADER_SIZE = 16;
    // Words of each worker, after the header
    private static readonly RECORD_SIZE = 0;
    private static readonly WORDS_PER_WORKER = 1;
    // Values
    private static readonly MINIMUM_AREA = 0;
    private static readonly RADIANCE_ERROR_THRESHOLD = 1;
    private static readonly POWER_ERROR_THRESHOLD_NUMERATOR = 2;
    private static readonly MAX_DIRECT_POTENTIAL = 3;
    private static readonly ITERATION_NUMBER = 4;
    private static readonly MAX_DIRECT_IMPORTANCE = 5;
    private static readonly VALUES_HEADER_SIZE = 8;

    private static readonly RECORD_MAXIMUM_BYTES = 2 ** 33;
    private static readonly ITEM_ROWS_MAXIMUM_BYTES = 2 ** 32;
    private static readonly ITEM_RESULTS_MAXIMUM_BYTES = 2 ** 34;
    private static readonly FORK_TABLE_MAXIMUM_BYTES = 2 ** 31;
    private static readonly FORK_DATA_MAXIMUM_BYTES = 2 ** 32;
    private static readonly PENDING_TASKS_MAXIMUM_BYTES = 2 ** 30;
    private static readonly WAIT_MILLISECONDS = 1000;

    private static workerFactory: RefinementWorkerFactory | null = null;
    private static layoutChannelFactory: RefinementLayoutChannelFactory | null = null;
    /// OWN: workers of the current solve, or null; released when it ends
    private static current: RefinementWorkers | null = null;
    private static joined = false;
    private static missingFactoryReported = false;
    private static memoryReclaimer: (() => void) | null = null;
    private static channelCount = 0;

    private readonly numberOfThreads: number;
    private readonly worker: number;
    /// BORROW: shared memory of the solve, of the thread that made the request; every worker refers to it
    private readonly controlRef: Int32Array;
    /// BORROW: shared memory of the solve, of the thread that made the request; every worker refers to it
    private readonly valuesRef: Float64Array;
    private readonly records: Float64Array[];
    private readonly itemRows: Int32Array;
    private readonly itemResults: Int32Array;
    private readonly forkTable: Int32Array;
    private readonly forkData: Float64Array;
    private readonly pendingTasks: Int32Array;
    /// OWN: part of this object; released with it
    private readonly nextItem: SharedCounter;
    /// OWN: part of this object; released with it
    private readonly mutex: SharedLock;
    /// OWN: part of this object; released with it
    private readonly condition: SharedCondition;
    /// OWN: part of this object; released with it
    private readonly barrier: SharedBarrier;
    /// OWN: channel of this thread, null without other threads; closed with this object
    private readonly channel: RefinementLayoutChannel | null; // Null without other threads
    /// OWN: worker threads of the solve; closed and released with this object
    private readonly executors: WorkerExecutor<RefinementWorkerRequest, null>[] = [];

    // Main thread: what was published of the tables
    private layoutSequence = 0;
    private publishedElementChunks = 0;
    private publishedLinkChunks = 0;
    private publishedListChunks = 0;
    private readonly publishedSegmentChunks: number[] = [];
    // Worker: its state, from the first layout on
    /// OWN: data of the worker thread, null in the main one; released with this object
    private workerSetup: RefinementWorkerSetup | null = null;

    /// BORROW: `requestRef`: valid during the call
    private constructor(requestRef: RefinementWorkerRequest) {
        this.numberOfThreads = requestRef.threads;
        this.worker = requestRef.worker;
        this.controlRef = requestRef.control;
        this.valuesRef = requestRef.values;
        // Views that follow the length of their growable buffers
        this.records = requestRef.records.map((view: Float64Array): Float64Array => new Float64Array(view.buffer));
        this.itemRows = new Int32Array(requestRef.itemRows.buffer);
        this.itemResults = new Int32Array(requestRef.itemResults.buffer);
        this.forkTable = new Int32Array(requestRef.forkTable.buffer);
        this.forkData = new Float64Array(requestRef.forkData.buffer);
        this.pendingTasks = new Int32Array(requestRef.pendingTasks.buffer);
        const wait = RefinementWorkers.WAIT_MILLISECONDS;
        this.nextItem = new SharedCounter(this.controlRef, RefinementWorkers.NEXT_ITEM);
        this.mutex = new SharedLock(this.controlRef, RefinementWorkers.LOCK, wait);
        this.condition = new SharedCondition(this.controlRef, RefinementWorkers.CONDITION, this.mutex, wait);
        this.barrier = new SharedBarrier(
            this.controlRef,
            RefinementWorkers.BARRIER_COUNT,
            RefinementWorkers.BARRIER_GENERATION,
            requestRef.threads,
            wait,
            RefinementWorkers.FAILED,
        );
        this.channel =
            requestRef.threads > 1 && RefinementWorkers.layoutChannelFactory !== null
                ? RefinementWorkers.layoutChannelFactory(requestRef.channel)
                : null;
        for (let k = 0; k <= GalerkinLinkListTable.MAXIMUM_CLASS; k++) {
            this.publishedSegmentChunks.push(0);
        }
    }

    /** Sets how the workers are created (normally a Node worker module) */
    public static setWorkerFactory(factory: RefinementWorkerFactory | null): void {
        RefinementWorkers.workerFactory = factory;
    }

    /**
    Sets how the layout channels are made (for Node, a BroadcastChannel); without
    one, the main thread is the only worker
    */
    public static setLayoutChannelFactory(factory: RefinementLayoutChannelFactory | null): void {
        RefinementWorkers.layoutChannelFactory = factory;
    }

    /**
    Sets what every worker runs after each refinement phase to give back the
    memory of its scratch, normally a garbage collection, or null for nothing
    */
    public static setMemoryReclaimer(reclaimer: (() => void) | null): void {
        RefinementWorkers.memoryReclaimer = reclaimer;
    }

    /**
    Called by the worker module, before it serves (RefinementWorkerRuntime). A
    worker that ends badly (i.e. a fatal error) must not leave the others
    waiting for it: its module calls failWorker when it exits so
    */
    /// BORROW: `requestRef`: kept by the new object; must outlive it
    public static join(requestRef: RefinementWorkerRequest): void {
        /// OWN: kept in attribute `current`
        const workers = new RefinementWorkers(requestRef);
        RefinementWorkers.current = workers;
        RefinementWorkers.joined = true;
    }

    /** The worker failed (called by its worker module) */
    public static failWorker(): void {
        if (RefinementWorkers.current !== null) {
            RefinementWorkers.current.fail();
        }
    }

    /** True in a worker thread (not the main one) */
    public static isWorker(): boolean {
        return RefinementWorkers.joined;
    }

    /**
    Called before the first element of the solve is made: with parallel Jacobi
    over several threads, in the main thread, places the tables of the state in
    a SharedRegion (a worker keeps the heap: its own tables are only those of its
    initialization, replaced by the attached ones)
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    public static prepareAllocator(galerkinStateRef: GalerkinState): void {
        if (
            RefinementWorkers.isWorker() ||
            galerkinStateRef.getGalerkinIterationMethod() !== GalerkinIterationMethod.PARALLEL_JACOBI ||
            galerkinStateRef.getNumberOfThreads() === 1 ||
            RefinementWorkers.workerFactory === null ||
            RefinementWorkers.layoutChannelFactory === null ||
            !SharedMemorySupport.isAvailable()
        ) {
            return;
        }
        if (galerkinStateRef.hasElements() || galerkinStateRef.getArrayAllocator() instanceof SharedArrayAllocator) {
            return;
        }
        galerkinStateRef.setArrayAllocator(new SharedArrayAllocator(new SharedRegion()));
    }

    /**
    The threads of a parallel Jacobi iteration (main thread). The first call
    starts the workers; with one thread, or when the state is not shared (no
    worker factory, no shared memory), the main thread is the only worker
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    /// BORROW (return): attribute `current`, made here when there is none
    public static forThreads(numberOfThreads: number, galerkinStateRef: GalerkinState): RefinementWorkers {
        /// BORROW: attribute `current`; valid in this function
        const currentRef = RefinementWorkers.current;
        if (currentRef !== null) {
            return currentRef;
        }

        let threads = numberOfThreads;
        if (threads > 1 && !(galerkinStateRef.getArrayAllocator() instanceof SharedArrayAllocator)) {
            if (!RefinementWorkers.missingFactoryReported) {
                RefinementWorkers.missingFactoryReported = true;
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.WARNING,
                    "RefinementWorkers::forThreads",
                    "No parallel Jacobi workers can be created here: refining in one thread",
                );
            }
            threads = 1;
        }

        const buffer = (bytes: number, maximumBytes: number): SharedArrayBuffer =>
            SharedMemorySupport.newBuffer(bytes, maximumBytes);
        const records: Float64Array[] = [];
        for (let w = 0; w < threads; w++) {
            records.push(new Float64Array(buffer(8 * 1024, RefinementWorkers.RECORD_MAXIMUM_BYTES)));
        }
        RefinementWorkers.channelCount++;
        /// OWN: released at the end of this function
        const request: RefinementWorkerRequest = {
            worker: 0,
            threads,
            channel: "galerkin-refinement-layout-" + String(RefinementWorkers.channelCount),
            control: SharedMemorySupport.newWords(
                RefinementWorkers.HEADER_SIZE + RefinementWorkers.WORDS_PER_WORKER * threads,
            ),
            values: new Float64Array(
                SharedMemorySupport.newBuffer(8 * (RefinementWorkers.VALUES_HEADER_SIZE + 2 * threads)),
            ),
            records,
            itemRows: new Int32Array(buffer(4 * 1024, RefinementWorkers.ITEM_ROWS_MAXIMUM_BYTES)),
            itemResults: new Int32Array(buffer(4 * 1024, RefinementWorkers.ITEM_RESULTS_MAXIMUM_BYTES)),
            forkTable: new Int32Array(buffer(4 * 1024, RefinementWorkers.FORK_TABLE_MAXIMUM_BYTES)),
            forkData: new Float64Array(buffer(8 * 1024, RefinementWorkers.FORK_DATA_MAXIMUM_BYTES)),
            pendingTasks: new Int32Array(buffer(4 * 1024, RefinementWorkers.PENDING_TASKS_MAXIMUM_BYTES)),
        };
        /// OWN: kept in attribute `current`, returned to the caller
        const workers = new RefinementWorkers(request);
        RefinementWorkers.current = workers;
        for (let w = 1; w < threads; w++) {
            /// BORROW: object of another owner; valid in this function
            const executorRef = RefinementWorkers.workerFactory!();
            workers.executors.push(executorRef);
            // Never answers while the program runs: the worker ends with it
            executorRef.execute({ ...request, worker: w }).catch((): void => {
                workers.fail();
            });
        }
        return workers;
    }

    /** The workers of this thread, or null */
    /// BORROW (return): attribute `current`
    public static getCurrent(): RefinementWorkers | null {
        return RefinementWorkers.current;
    }

    /** Number of threads refining (the main one and the workers) */
    public getNumberOfWorkers(): number {
        return this.records.length;
    }

    /** The worker number of this thread: 0 for the main thread */
    public getWorker(): number {
        return this.worker;
    }

    public getControl(): Int32Array {
        return this.controlRef;
    }

    /** The counter the items are taken from */
    /// BORROW (return): attribute `nextItem`
    public getNextItem(): SharedCounter {
        return this.nextItem;
    }

    public getRecordEvents(worker: number): Float64Array {
        return this.records[worker]!;
    }

    public getItemRows(): Int32Array {
        return this.itemRows;
    }

    public getItemResults(): Int32Array {
        return this.itemResults;
    }

    public getForkTable(): Int32Array {
        return this.forkTable;
    }

    public getForkData(): Float64Array {
        return this.forkData;
    }

    public getPendingTasks(): Int32Array {
        return this.pendingTasks;
    }

    /** The number of items of the iteration (after startIteration) */
    public getNumberOfItems(): number {
        return this.controlRef[RefinementWorkers.NUMBER_OF_ITEMS]!;
    }

    /** The number of the element whose hierarchy is refined (after startIteration) */
    public getParentElement(): number {
        return this.controlRef[RefinementWorkers.PARENT_ELEMENT]!;
    }

    /**
    Makes the growable buffer of the view hold at least the given number of
    elements (only the thread that writes it grows it)
    */
    public static ensureLength(view: Float64Array | Int32Array, length: number): void {
        if (!SharedMemorySupport.ensureLength(view, length)) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "RefinementWorkers::ensureLength",
                "Parallel Jacobi shared memory exhausted",
            );
        }
    }

    public lock(): void {
        this.mutex.lock();
    }

    public unlock(): void {
        this.mutex.unlock();
    }

    /** Condition.await: called with the lock, which it releases while waiting */
    public await(): void {
        this.condition.await();
    }

    public signal(): void {
        this.condition.signal();
    }

    public signalAll(): void {
        this.condition.signalAll();
    }

    /** A worker failed: the others stop */
    public fail(): void {
        Atomics.store(this.controlRef, RefinementWorkers.FAILED, 1);
        this.condition.wakeAll();
        this.barrier.wakeAll();
        this.mutex.wakeAll();
    }

    public hasFailed(): boolean {
        return this.barrier.hasFailed();
    }

    private arrive(lastAction: (() => void) | null): void {
        if (!this.barrier.arrive(lastAction)) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "RefinementWorkers::arrive",
                "A refinement worker failed",
            );
        }
    }

    /**
    Main thread, start of an iteration: publishes the item rows (the links of
    the element lists, in the serial order), the refinement thresholds of the
    state, the number of the element refined and the new chunks of the tables,
    and lets the workers go
    @param input the input of the workers, asked for once (first iteration)
    */
    /// BORROW: `parentElementRef`, `galerkinStateRef`: valid during the call
    public startIteration(
        itemRows: number[],
        parentElementRef: GalerkinElement,
        galerkinStateRef: GalerkinState,
        input: () => RefinementWorkerInputData,
    ): void {
        // All the workers wait for the iteration (and made their layout channel)
        this.arrive(null);

        const numberOfItems = itemRows.length;
        RefinementWorkers.ensureLength(this.itemRows, numberOfItems);
        for (let i = 0; i < numberOfItems; i++) {
            this.itemRows[i] = itemRows[i]!;
        }
        this.controlRef[RefinementWorkers.NUMBER_OF_ITEMS] = numberOfItems;
        this.controlRef[RefinementWorkers.PARENT_ELEMENT] = parentElementRef.getNumber();
        const values = this.valuesRef;
        values[RefinementWorkers.MINIMUM_AREA] = galerkinStateRef.getRefinementMinimumArea();
        values[RefinementWorkers.RADIANCE_ERROR_THRESHOLD] = galerkinStateRef.getRefinementRadianceErrorThreshold();
        values[RefinementWorkers.POWER_ERROR_THRESHOLD_NUMERATOR] =
            galerkinStateRef.getRefinementPowerErrorThresholdNumerator();
        values[RefinementWorkers.MAX_DIRECT_POTENTIAL] = galerkinStateRef.getRefinementMaxDirectPotential();
        values[RefinementWorkers.ITERATION_NUMBER] = galerkinStateRef.getIterationNumber();
        values[RefinementWorkers.MAX_DIRECT_IMPORTANCE] = galerkinStateRef
            .getDirectPotentials()!
            .getMaximumImportance();
        if (this.getNumberOfWorkers() > 1) {
            this.publishLayout(galerkinStateRef, input);
        }
        // Done here, by the main thread, while the workers wait at the next
        // barrier: an action given to arrive would be run only if the main thread
        // arrived last (the last thread runs its own action; the workers give
        // none), and otherwise the counters of the previous iteration would stay
        RefinementWorkers.ensureLength(this.itemResults, 4 * numberOfItems);
        this.nextItem.set(0);
        Atomics.store(this.controlRef, RefinementWorkers.PENDING_COUNT, 0);
        Atomics.store(this.controlRef, RefinementWorkers.RUNNING, 0);
        Atomics.store(this.controlRef, RefinementWorkers.FORK_COUNT, 0);
        Atomics.store(this.controlRef, RefinementWorkers.FORK_DATA_SIZE, 0);

        this.arrive(null);
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    private publishLayout(galerkinStateRef: GalerkinState, input: () => RefinementWorkerInputData): void {
        /// BORROW: result of `GalerkinState.getElements`; valid in this function
        const elementsRef = galerkinStateRef.getElements();
        /// BORROW: result of `GalerkinState.getLinks`; valid in this function
        const linksRef = galerkinStateRef.getLinks();
        /// BORROW: result of `GalerkinState.getLinkLists`; valid in this function
        const listsRef = galerkinStateRef.getLinkLists();
        const elementChunks: Array<{ index: number; columns: GalerkinElementTableColumns }> = [];
        for (let i = this.publishedElementChunks; i < elementsRef.getNumberOfChunks(); i++) {
            elementChunks.push({ index: i, columns: elementsRef.getChunkColumns(i) });
        }
        this.publishedElementChunks = elementsRef.getNumberOfChunks();
        const linkChunks: Array<{ index: number; columns: GalerkinLinkTableColumns }> = [];
        for (let i = this.publishedLinkChunks; i < linksRef.getNumberOfChunks(); i++) {
            linkChunks.push({ index: i, columns: linksRef.getChunkColumns(i) });
        }
        this.publishedLinkChunks = linksRef.getNumberOfChunks();
        const listChunks: Array<{ index: number; columns: GalerkinLinkListTableChunk }> = [];
        for (let i = this.publishedListChunks; i < listsRef.getNumberOfChunks(); i++) {
            /// BORROW: result of `GalerkinLinkListTable.getChunk`; valid in this function
            const chunkRef = listsRef.getChunk(i);
            if (chunkRef !== undefined) {
                listChunks.push({ index: i, columns: chunkRef });
            }
        }
        this.publishedListChunks = listsRef.getNumberOfChunks();
        const segmentChunks: Array<{ segmentClass: number; index: number; rows: Int32Array }> = [];
        for (let k = GalerkinLinkListTable.MINIMUM_CLASS; k <= GalerkinLinkListTable.MAXIMUM_CLASS; k++) {
            for (let i = this.publishedSegmentChunks[k]!; i < listsRef.getNumberOfSegmentChunks(k); i++) {
                segmentChunks.push({ segmentClass: k, index: i, rows: listsRef.getSegmentChunk(k, i) });
            }
            this.publishedSegmentChunks[k] = listsRef.getNumberOfSegmentChunks(k);
        }
        this.layoutSequence++;
        /// OWN: released at the end of this function
        const layout: RefinementLayout = {
            sequence: this.layoutSequence,
            input: this.layoutSequence === 1 ? input() : null,
            coefficientsPerElement: elementsRef.getCoefficientsPerElement(),
            coefficientsPerLink: linksRef.getCoefficientsPerLink(),
            numberOfElements: elementsRef.size(),
            elementChunks,
            linkChunks,
            listChunks,
            segmentChunks,
        };
        this.channel!.postMessage(layout);
        Atomics.store(this.controlRef, RefinementWorkers.LAYOUT_SEQUENCE, this.layoutSequence);
    }

    /**
    Worker, start of an iteration: waits for it, attaches the new chunks of the
    main thread's tables (the first time, makes its state with the
    initializer) and takes the thresholds of the iteration
    */
    /// BORROW (return): `setupRef`
    private startWorkerIteration(initializer: RefinementWorkerInitializer): RefinementWorkerSetup {
        this.arrive(null);
        this.arrive(null);
        const sequence = Atomics.load(this.controlRef, RefinementWorkers.LAYOUT_SEQUENCE);
        while (this.layoutSequence < sequence) {
            const received = this.channel!.receive();
            if (received === undefined) {
                if (this.hasFailed()) {
                    VsdkLogger.reportMessage(
                        null,
                        VsdkLogger.FATAL_ERROR,
                        "RefinementWorkers::startWorkerIteration",
                        "A refinement worker failed",
                    );
                }
                // The message is on its way
                Atomics.wait(this.controlRef, RefinementWorkers.HEADER_SIZE - 1, 0, 1);
                continue;
            }
            this.attachLayout(received as RefinementLayout, initializer);
        }
        /// BORROW: attribute `workerSetup`; valid in this function
        const setupRef = this.workerSetup;
        if (setupRef === null) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "RefinementWorkers::startWorkerIteration",
                "No table layout for the worker",
            );
        }
        /// BORROW: attribute `galerkinState`; valid in this function
        const galerkinStateRef = setupRef!.galerkinState;
        const values = this.valuesRef;
        galerkinStateRef.setRefinementMinimumArea(values[RefinementWorkers.MINIMUM_AREA]!);
        galerkinStateRef.setRefinementRadianceErrorThreshold(values[RefinementWorkers.RADIANCE_ERROR_THRESHOLD]!);
        galerkinStateRef.setRefinementPowerErrorThresholdNumerator(
            values[RefinementWorkers.POWER_ERROR_THRESHOLD_NUMERATOR]!,
        );
        galerkinStateRef.setRefinementMaxDirectPotential(values[RefinementWorkers.MAX_DIRECT_POTENTIAL]!);
        galerkinStateRef.setIterationNumber(values[RefinementWorkers.ITERATION_NUMBER]!);
        // The direct potential maxima of the main thread's table (its values are
        // not read by the refinement)
        galerkinStateRef
            .getDirectPotentials()!
            .setMaximums(
                values[RefinementWorkers.MAX_DIRECT_POTENTIAL]!,
                values[RefinementWorkers.MAX_DIRECT_IMPORTANCE]!,
            );
        return setupRef!;
    }

    /// BORROW: `layoutRef`: valid during the call
    private attachLayout(layoutRef: RefinementLayout, initializer: RefinementWorkerInitializer): void {
        if (layoutRef.sequence !== this.layoutSequence + 1) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "RefinementWorkers::attachLayout",
                "Parallel Jacobi table layouts out of order",
            );
        }
        this.layoutSequence = layoutRef.sequence;
        if (layoutRef.sequence === 1) {
            // The attached tables of the main thread's state, then the worker's
            // state over them
            if (layoutRef.input === null) {
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.FATAL_ERROR,
                    "RefinementWorkers::attachLayout",
                    "The first table layout carries no worker input",
                );
            }
            /// OWN: released at the end of this function
            const elements = new GalerkinElementTable(layoutRef.coefficientsPerElement, null);
            /// OWN: released at the end of this function
            const links = new GalerkinLinkTable(layoutRef.coefficientsPerLink, elements, null);
            /// OWN: released at the end of this function
            const lists = new GalerkinLinkListTable(null);
            RefinementWorkers.attachChunks(layoutRef, elements, links, lists);
            /// BORROW: object of another owner; valid in this function
            const setupRef = initializer(layoutRef.input!, elements, links, lists);
            /// BORROW: attribute `galerkinState`; valid in this function
            const galerkinStateRef = setupRef.galerkinState;
            elements.setHandleFactory(
                (number: number): GalerkinElement =>
                    new GalerkinElement(galerkinStateRef, number, elements, GalerkinElement.ATTACHED),
            );
            this.workerSetup = setupRef;
            return;
        }
        /// BORROW: attribute `galerkinState`; valid in this function
        const galerkinStateRef = this.workerSetup!.galerkinState;
        RefinementWorkers.attachChunks(
            layoutRef,
            galerkinStateRef.getElements(),
            galerkinStateRef.getLinks(),
            galerkinStateRef.getLinkLists(),
        );
    }

    /// BORROW: `layoutRef`, `elementsRef`, `linksRef`, `listsRef`: valid during the call
    private static attachChunks(
        layoutRef: RefinementLayout,
        elementsRef: GalerkinElementTable,
        linksRef: GalerkinLinkTable,
        listsRef: GalerkinLinkListTable,
    ): void {
        for (const chunk of layoutRef.elementChunks) {
            elementsRef.attachChunk(chunk.index, chunk.columns);
        }
        elementsRef.setAttachedSize(layoutRef.numberOfElements);
        for (const chunk of layoutRef.linkChunks) {
            linksRef.attachChunk(chunk.index, chunk.columns);
        }
        for (const chunk of layoutRef.listChunks) {
            // A structured clone: the columns, without the prototype
            listsRef.attachChunk(chunk.index, GalerkinLinkListTableChunk.fromStructuredClone(chunk.columns));
        }
        for (const chunk of layoutRef.segmentChunks) {
            listsRef.attachSegmentChunk(chunk.segmentClass, chunk.index, chunk.rows);
        }
    }

    /**
    End of the refinement phase of an iteration: publishes the size of this
    thread's record and its shadow ray counters, and waits for all the threads
    */
    /// BORROW: `shadowStatisticsRef`: valid during the call
    public endRefinement(recordSize: number, shadowStatisticsRef: RenderRayStatistics): void {
        const base = RefinementWorkers.HEADER_SIZE + RefinementWorkers.WORDS_PER_WORKER * this.worker;
        this.controlRef[base + RefinementWorkers.RECORD_SIZE] = recordSize;
        const shadow = RefinementWorkers.VALUES_HEADER_SIZE + 2 * this.worker;
        this.valuesRef[shadow] = shadowStatisticsRef.getShadowRays();
        this.valuesRef[shadow + 1] = shadowStatisticsRef.getShadowCacheHits();
        this.arrive(null);
    }

    /** After endRefinement: the shadow ray counters of all the threads, in their order */
    /// BORROW: `shadowStatisticsRef`: valid during the call
    public addShadowStatistics(shadowStatisticsRef: RenderRayStatistics): void {
        // The counters in the order of RenderRayStatistics.exportCounters: rays,
        // shadow rays, shadow cache hits, reflected, refracted, transmitted
        const counters = new Float64Array(6);
        for (let w = 0; w < this.getNumberOfWorkers(); w++) {
            const shadow = RefinementWorkers.VALUES_HEADER_SIZE + 2 * w;
            counters[1] = this.valuesRef[shadow]!;
            counters[2] = this.valuesRef[shadow + 1]!;
            shadowStatisticsRef.addCounters(counters);
        }
    }

    /**
    Worker: takes part in the refinement phase of every iteration
    (refinementPhase runs it, with the state the initializer made from
    the first layout), until the program ends; never returns
    */
    public serve(
        initializer: RefinementWorkerInitializer,
        refinementPhase: (setup: RefinementWorkerSetup, parentElement: GalerkinElement) => void,
    ): never {
        for (;;) {
            /// BORROW: result of `RefinementWorkers.startWorkerIteration`; valid in this function
            const setupRef = this.startWorkerIteration(initializer);
            /// BORROW: result of `GalerkinState.getElements`; valid in this function
            const elementsRef = setupRef.galerkinState.getElements();
            /// ARENA: result of `GalerkinElementTable.getElement`; valid in this function
            const parentElementRef = elementsRef.getElement(this.getParentElement())!;
            refinementPhase(setupRef, parentElementRef);
            elementsRef.forgetTransientHandles();
            if (RefinementWorkers.memoryReclaimer !== null) {
                RefinementWorkers.memoryReclaimer();
            }
        }
    }
}
