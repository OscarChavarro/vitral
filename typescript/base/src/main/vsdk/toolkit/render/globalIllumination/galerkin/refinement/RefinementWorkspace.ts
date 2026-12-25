import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import type { GalerkinCandidateList } from "../shaftCulling/GalerkinCandidateList.js";
import type { GalerkinVisibilityWorkspace } from "../shaftCulling/GalerkinVisibilityWorkspace.js";
import type { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinElementTable } from "../hierarchicalModel/GalerkinElementTable.js";
import { GalerkinLinkTable } from "../hierarchicalModel/GalerkinLinkTable.js";
import type { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { Interaction } from "../hierarchicalModel/Interaction.js";
import type { FormFactorWorkspace } from "../hierarchicalModel/FormFactorWorkspace.js";
import type { ScratchVisibilityWorkspace } from "../hierarchicalModel/ScratchVisibilityWorkspace.js";
import { RefinementWorkers } from "./RefinementWorkers.js";
import { HeapArrayAllocator } from "../../../../common/memoryManagement/HeapArrayAllocator.js";

/** Makes sure the element is regularly subdivided (committed or not, by the caller) */
export type RefinementSubdivider = (element: GalerkinElement) => void;

/**
What the refinement of one interaction did to shared state, recorded by a
parallel Jacobi worker instead of being done at once, so that it can be done
later in the serial order:
- SUBDIVISION: the element was regularly subdivided (or already was); its new
  children get their ids when the event is committed
- LINK: a refined interaction, created by the worker but not yet counted, to
  store with its receiver and transport light over
- FORK: the refinement of a sub-interaction left to another task (by its index
  in the scheduler); the events of that task go here

TypeScript adaptation: the workers share no objects (see RefinementWorkers),
so events are numbers in the shared record of their worker, which the main
thread reads when it commits (read). An element is named by the number of the
nearest of its ancestors (or itself) that is a row of the shared element table
(the sub-elements made during the refinement phase are UNCOMMITTED rows of
the scratch table of their thread) and the child numbers of the path from it;
a link by its two elements and its numbers (it is the interaction
Interaction.interactionDuplicate would create, but not counted). The C++
NODES_TOO_CLOSE event is not needed: the TypeScript form factor code does not
report that warning.
*/
export class RefinementEvent {
    public static readonly SUBDIVISION = 0;
    public static readonly LINK = 2;
    public static readonly FORK = 3;

    private kind = RefinementEvent.LINK;
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    private receiverRef: GalerkinElement | null = null;
    /// ARENA: link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    private linkRef: Interaction | null = null;
    private task = 0;

    public getKind(): number {
        return this.kind;
    }

    /** The subdivided element */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getReceiver(): GalerkinElement {
        return this.receiverRef!;
    }

    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    public getLink(): Interaction {
        return this.linkRef!;
    }

    public getTask(): number {
        return this.task;
    }

    /**
    Writes the reference of an element at the end of the numbers
    */
    /// BORROW: `elementRef`: valid during the call
    public static writeElement(numbers: number[], elementRef: GalerkinElement): void {
        const start = numbers.length;
        /// ARENA: parameter `elementRef`, result of `GalerkinElement.getParent`; valid in this function
        let baseRef: GalerkinElement = elementRef;
        let depth = 0;
        numbers.push(0, 0);
        while (GalerkinElementTable.isScratchNumber(baseRef.getNumber())) {
            numbers.push(baseRef.getChildNumber());
            depth++;
            baseRef = baseRef.getParent() as GalerkinElement;
        }
        numbers[start] = baseRef.getNumber();
        numbers[start + 1] = depth;
        // Child numbers from the base element down
        for (let i = start + 2, j = numbers.length - 1; i < j; i++, j--) {
            const t = numbers[i]!;
            numbers[i] = numbers[j]!;
            numbers[j] = t;
        }
    }

    /**
    The element of the reference at offset, subdivided along the path where it
    was not yet (by the subdivider: committed by the main thread's commit,
    uncommitted during the refinement phase)
    @param position in: offset of the reference; out: offset after it
    */
    /// BORROW: `elementsRef`: valid during the call
    /// ARENA (return): `elementRef`
    public static readElement(
        numbers: Float64Array,
        position: number[],
        elementsRef: GalerkinElementTable,
        subdivider: RefinementSubdivider,
    ): GalerkinElement {
        let offset = position[0]!;
        /// ARENA: result of `GalerkinElementTable.getElement`, element of `elementRef.getRegularSubElements()`; valid
        /// in this function
        let elementRef = elementsRef.getElement(numbers[offset]!) ?? undefined;
        if (elementRef === undefined) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "RefinementEvent::readElement",
                "Unknown element in a parallel Jacobi record",
            );
        }
        const depth = numbers[offset + 1]!;
        offset += 2;
        for (let k = 0; k < depth; k++) {
            subdivider(elementRef!);
            elementRef = elementRef!.getRegularSubElements()![numbers[offset++]!] as GalerkinElement;
        }
        position[0] = offset;
        return elementRef!;
    }

    /**
    Main thread's commit: reads the event at the offset (creating, in the shared
    tables, the elements and the link it names)
    @return the offset of the next event
    */
    /// BORROW: `elementsRef`: valid during the call
    public read(
        numbers: Float64Array,
        offset: number,
        elementsRef: GalerkinElementTable,
        subdivider: RefinementSubdivider,
    ): number {
        const position = [offset + 1];
        this.kind = numbers[offset]!;
        switch (this.kind) {
            case RefinementEvent.SUBDIVISION:
                this.receiverRef = RefinementEvent.readElement(numbers, position, elementsRef, subdivider);
                break;
            case RefinementEvent.LINK: {
                /// ARENA: result of `RefinementEvent.readElement`; valid in this function
                const receiverRef = RefinementEvent.readElement(numbers, position, elementsRef, subdivider);
                /// ARENA: result of `RefinementEvent.readElement`; valid in this function
                const sourceRef = RefinementEvent.readElement(numbers, position, elementsRef, subdivider);
                // A row of the shared link table, not counted (the commit counts it
                // and keeps it with its receiver, as C++ does with the row of
                // Interaction.uncountedDuplicate)
                /// ARENA: result of `Interaction.createWork`; valid in this function
                const linkRef = Interaction.createWork(receiverRef.getGalerkinState());
                linkRef.setReceiverElement(receiverRef);
                linkRef.setSourceElement(sourceRef);
                let p = position[0]!;
                linkRef.setNumberOfBasisFunctionsOnReceiver(numbers[p++]!);
                linkRef.setNumberOfBasisFunctionsOnSource(numbers[p++]!);
                linkRef.setNumberOfReceiverCubaturePositions(numbers[p++]!);
                linkRef.setVisibility(numbers[p++]!);
                linkRef.setDeltaK(numbers[p++]!);
                const n = numbers[p++]!;
                const K = linkRef.getK();
                for (let i = 0; i < n; i++) {
                    K[i] = numbers[p++]!;
                }
                if ((linkRef.getNumberOfReceiverCubaturePositions() & 0xff) > 1) {
                    VsdkLogger.reportMessage(
                        linkRef,
                        VsdkLogger.FATAL_ERROR,
                        "interactionCreate",
                        "Not yet implemented for higher order approximations",
                    );
                }
                position[0] = p;
                this.linkRef = linkRef;
                break;
            }
            case RefinementEvent.FORK:
                this.task = numbers[position[0]!]!;
                position[0] = position[0]! + 1;
                break;
            default:
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.FATAL_ERROR,
                    "RefinementEvent::read",
                    "Corrupt parallel Jacobi record",
                );
        }
        return position[0]!;
    }
}

/**
The events of the interactions refined by one worker, in the order in which
the worker refined them (TypeScript: in the shared buffer of the worker, see
RefinementWorkers; an event is named by its offset there)
*/
export class RefinementRecord {
    private readonly events: Float64Array;
    private size = 0;
    private readonly scratch: number[] = [];

    public constructor(events: Float64Array) {
        this.events = events;
    }

    public getSize(): number {
        return this.size;
    }

    public clear(): void {
        this.size = 0;
    }

    private append(numbers: number[]): void {
        RefinementWorkers.ensureLength(this.events, this.size + numbers.length);
        const events = this.events;
        let s = this.size;
        for (let i = 0; i < numbers.length; i++) {
            events[s++] = numbers[i]!;
        }
        this.size = s;
        numbers.length = 0;
    }

    /// BORROW: `elementRef`: valid during the call
    public addSubdivision(elementRef: GalerkinElement): void {
        const numbers = this.scratch;
        numbers.push(RefinementEvent.SUBDIVISION);
        RefinementEvent.writeElement(numbers, elementRef);
        this.append(numbers);
    }

    /**
    The link interactionDuplicate would make of the interaction
    */
    /// BORROW: `interactionRef`: valid during the call
    public addLink(interactionRef: Interaction): void {
        const numbers = this.scratch;
        numbers.push(RefinementEvent.LINK);
        RefinementEvent.writeElement(numbers, interactionRef.getReceiverElement());
        RefinementEvent.writeElement(numbers, interactionRef.getSourceElement());
        numbers.push(
            interactionRef.getNumberOfBasisFunctionsOnReceiver() ?? 0,
            interactionRef.getNumberOfBasisFunctionsOnSource() ?? 0,
            interactionRef.getNumberOfReceiverCubaturePositions() ?? 0,
            interactionRef.getVisibility() ?? 0,
            interactionRef.getDeltaK() ?? 0.0,
        );
        let n =
            (interactionRef.getNumberOfBasisFunctionsOnReceiver() & 0xff) *
            (interactionRef.getNumberOfBasisFunctionsOnSource() & 0xff);
        if (n <= 0) {
            n = 1;
        }
        numbers.push(n);
        const K = interactionRef.getK();
        for (let i = 0; i < n; i++) {
            numbers.push(K !== null && i < K.length ? (K[i] ?? 0.0) : 0.0);
        }
        this.append(numbers);
    }

    public addFork(task: number): void {
        const numbers = this.scratch;
        numbers.push(RefinementEvent.FORK, task);
        this.append(numbers);
    }
}

/**
A task of a parallel Jacobi iteration: one interaction of an element list
(refined as refineInteraction does), or a sub-interaction between two
elements forked by a subdivision (refined as refineSubInteraction does). Once
run by a worker, the result: whether a top-level interaction was refined
(replaced by the links of its events) and the range [firstEvent, endEvent) of
its events in the record of that worker
(TypeScript: the result is kept in the shared memory of the scheduler, which
fills it in when it hands the task out for the commit)
*/
export class RefinementTask {
    /// ARENA: link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    private readonly interactionRef: unknown;
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    private readonly receiverRef: GalerkinElement | null;
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    private readonly sourceRef: GalerkinElement | null;
    /// BORROW: candidate list of the state; valid during the iteration
    private readonly candidatesListRef: GalerkinCandidateList | null;
    private readonly index: number;
    private worker = -1;
    private firstEvent = 0;
    private endEvent = 0;
    private refined = false;

    /**
    @param interaction an entry of an element list (an Interaction, or kept as it is)
    @param receiverRef, source, candidatesList those of a sub-interaction
    @param index of the item or of the forked task
    */
    /// ARENA: `receiverRef`, `sourceRef`: element of the `GalerkinElementTable` of the state; released with its tree by
    /// the solver
    /// BORROW: `candidatesListRef`: kept in attribute `candidatesListRef`
    public constructor(
        interaction: unknown,
        receiverRef: GalerkinElement | null,
        sourceRef: GalerkinElement | null,
        candidatesListRef: GalerkinCandidateList | null,
        index: number,
    ) {
        this.interactionRef = interaction;
        this.receiverRef = receiverRef;
        this.sourceRef = sourceRef;
        this.candidatesListRef = candidatesListRef;
        this.index = index;
    }

    /** null for a sub-interaction */
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    public getInteraction(): unknown {
        return this.interactionRef;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getReceiver(): GalerkinElement {
        return this.receiverRef!;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getSource(): GalerkinElement {
        return this.sourceRef!;
    }

    /// BORROW (return): attribute `candidatesListRef`
    public getCandidatesList(): GalerkinCandidateList | null {
        return this.candidatesListRef;
    }

    public getIndex(): number {
        return this.index;
    }

    public getWorker(): number {
        return this.worker;
    }

    public getFirstEvent(): number {
        return this.firstEvent;
    }

    public getEndEvent(): number {
        return this.endEvent;
    }

    public isRefined(): boolean {
        return this.refined;
    }

    public setResult(inWorker: number, inFirstEvent: number, inEndEvent: number, inRefined: boolean): void {
        this.worker = inWorker;
        this.firstEvent = inFirstEvent;
        this.endEvent = inEndEvent;
        this.refined = inRefined;
    }
}

/**
The tasks of a parallel Jacobi iteration. The items (interactions of the
element lists, fixed before the workers start) are handed out in chunks
through a SharedCounter, without locking; the sub-interactions forked by
subdivisions go to a locked stack. Subdivisions fork only once the items are
all handed out, while few forked tasks wait, so that the many cheap items of
the late iterations cost no lock, and the few expensive ones of the early
iterations are shared. Workers end when no item is left, no forked task waits
and none runs (a running task may fork more).
TypeScript: the counters, the lock, the condition, the item rows (links of the
shared link table), the results and the forked tasks (their elements as
RefinementEvent references) are in the shared memory of RefinementWorkers.
*/
export class RefinementScheduler {
    private static readonly NO_CANDIDATES = 0;
    private static readonly CLUSTERED_GEOMETRY = 1;
    private static readonly SCENE_GEOMETRY = 2;

    /// BORROW: workers of the solve; must outlive this scheduler
    private readonly workersRef: RefinementWorkers;
    /// BORROW: shared memory of the solve, of `workersRef`; must outlive this scheduler
    private readonly controlRef: Int32Array;
    private readonly numberOfItems: number;
    private readonly chunk: number;
    private readonly forkThreshold: number;
    /// BORROW: state of the caller; must outlive this scheduler
    private readonly galerkinStateRef: GalerkinState;
    private readonly scratch: number[] = [];

    /**
    @param inChunk number of items handed out at once
    @param inForkThreshold sub-interactions are forked while fewer tasks wait
    */
    /// BORROW: `inWorkersRef`: kept in attribute `workersRef`
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef`
    public constructor(
        inWorkersRef: RefinementWorkers,
        inChunk: number,
        inForkThreshold: number,
        inGalerkinStateRef: GalerkinState,
    ) {
        this.workersRef = inWorkersRef;
        this.controlRef = inWorkersRef.getControl();
        this.numberOfItems = inWorkersRef.getNumberOfItems();
        this.chunk = inChunk;
        this.forkThreshold = inForkThreshold;
        this.galerkinStateRef = inGalerkinStateRef;
    }

    /**
    Hands out the next chunk of items, [range[0], range[1])
    @return false when all items were handed out
    */
    public takeItems(range: number[]): boolean {
        /// BORROW: result of `RefinementWorkers.getNextItem`; valid in this function
        const nextItemRef = this.workersRef.getNextItem();
        if (nextItemRef.get() >= this.numberOfItems) {
            return false;
        }
        const start = nextItemRef.getAndAdd(this.chunk);
        if (start >= this.numberOfItems) {
            return false;
        }
        range[0] = start;
        range[1] = start + this.chunk < this.numberOfItems ? start + this.chunk : this.numberOfItems;
        return true;
    }

    /** The item: the link of its row, with a handle of this thread */
    /// OWN (return): new object read from the shared memory; the caller owns it
    public getItem(index: number): RefinementTask {
        /// ARENA: result of `GalerkinLinkTable.getLink`; valid in this function
        const linkRef = this.galerkinStateRef.getLinks().getLink(this.workersRef.getItemRows()[index]!);
        return new RefinementTask(linkRef, null, null, null, index);
    }

    /** After the workers ended: the item, with its result */
    /// OWN (return): new object; the caller owns it
    public getItemWithResult(index: number): RefinementTask {
        /// OWN: returned to the caller
        const task = this.getItem(index);
        const results = this.workersRef.getItemResults();
        task.setResult(
            results[4 * index]!,
            results[4 * index + 1]!,
            results[4 * index + 2]!,
            results[4 * index + 3]! !== 0,
        );
        return task;
    }

    /** Result of a task run by the calling worker */
    /// BORROW: `taskRef`: valid during the call
    public setResult(
        taskRef: RefinementTask,
        worker: number,
        firstEvent: number,
        endEvent: number,
        refined: boolean,
    ): void {
        const results =
            taskRef.getInteraction() === null ? this.workersRef.getForkTable() : this.workersRef.getItemResults();
        const i = 4 * taskRef.getIndex();
        results[i] = worker;
        results[i + 1] = firstEvent;
        results[i + 2] = endEvent;
        results[i + 3] = refined ? 1 : 0;
    }

    public wantsMoreTasks(): boolean {
        return (
            this.workersRef.getNextItem().get() >= this.numberOfItems &&
            Atomics.load(this.controlRef, RefinementWorkers.PENDING_COUNT) < this.forkThreshold
        );
    }

    /// BORROW: `candidatesListRef`: valid during the call
    private candidatesKind(candidatesListRef: GalerkinCandidateList | null): number {
        if (candidatesListRef === null) {
            return RefinementScheduler.NO_CANDIDATES;
        }
        if (candidatesListRef === this.galerkinStateRef.getClusterWorld()) {
            return RefinementScheduler.CLUSTERED_GEOMETRY;
        }
        if (candidatesListRef === this.galerkinStateRef.getSceneWorld()) {
            return RefinementScheduler.SCENE_GEOMETRY;
        }
        VsdkLogger.reportMessage(
            null,
            VsdkLogger.FATAL_ERROR,
            "RefinementScheduler::fork",
            "Culled candidate lists can not be forked",
        );
        return RefinementScheduler.NO_CANDIDATES;
    }

    /// BORROW (return): result of `GalerkinState.getClusterWorld`, result of `GalerkinState.getSceneWorld`
    private candidatesOfKind(kind: number): GalerkinCandidateList | null {
        switch (kind) {
            case RefinementScheduler.CLUSTERED_GEOMETRY:
                return this.galerkinStateRef.getClusterWorld();
            case RefinementScheduler.SCENE_GEOMETRY:
                return this.galerkinStateRef.getSceneWorld();
            default:
                return null;
        }
    }

    /**
    @return the index of the new forked task
    */
    /// BORROW: `receiverRef`, `sourceRef`, `candidatesListRef`: valid during the call
    public fork(
        receiverRef: GalerkinElement,
        sourceRef: GalerkinElement,
        candidatesListRef: GalerkinCandidateList | null,
    ): number {
        const numbers = this.scratch;
        numbers.push(this.candidatesKind(candidatesListRef));
        RefinementEvent.writeElement(numbers, receiverRef);
        RefinementEvent.writeElement(numbers, sourceRef);

        /// BORROW: attribute `workersRef`; valid in this function
        const workersRef = this.workersRef;
        const control = this.controlRef;
        workersRef.lock();
        const index = control[RefinementWorkers.FORK_COUNT]!;
        const dataOffset = control[RefinementWorkers.FORK_DATA_SIZE]!;
        const forkData = workersRef.getForkData();
        RefinementWorkers.ensureLength(forkData, dataOffset + numbers.length);
        for (let i = 0; i < numbers.length; i++) {
            forkData[dataOffset + i] = numbers[i]!;
        }
        control[RefinementWorkers.FORK_DATA_SIZE] = dataOffset + numbers.length;
        numbers.length = 0;
        const forkTable = workersRef.getForkTable();
        RefinementWorkers.ensureLength(forkTable, 4 * (index + 1));
        forkTable[4 * index] = -1;
        forkTable[4 * index + 1] = dataOffset; // Until the task is run
        control[RefinementWorkers.FORK_COUNT] = index + 1;
        const pendingCount = control[RefinementWorkers.PENDING_COUNT]!;
        const pendingTasks = workersRef.getPendingTasks();
        RefinementWorkers.ensureLength(pendingTasks, pendingCount + 1);
        pendingTasks[pendingCount] = index;
        Atomics.add(control, RefinementWorkers.PENDING_COUNT, 1);
        workersRef.signal();
        workersRef.unlock();
        return index;
    }

    /**
    Takes a forked task, waiting for one while other tasks run (call it once
    all items were handed out, and done() after running the task)
    @param subdivider subdivides (uncommitted) the elements of the task in this thread
    @return the task, or null when all are done (or a worker failed)
    */
    /// OWN (return): new object read from the shared memory, or null; the caller owns it
    public takeForked(subdivider: RefinementSubdivider): RefinementTask | null {
        /// BORROW: attribute `workersRef`; valid in this function
        const workersRef = this.workersRef;
        const control = this.controlRef;
        workersRef.lock();
        while (
            control[RefinementWorkers.PENDING_COUNT] === 0 &&
            control[RefinementWorkers.RUNNING]! > 0 &&
            !workersRef.hasFailed()
        ) {
            workersRef.await();
        }
        let index = -1;
        let dataOffset = 0;
        if (control[RefinementWorkers.PENDING_COUNT]! > 0 && !workersRef.hasFailed()) {
            const pendingCount = control[RefinementWorkers.PENDING_COUNT]! - 1;
            index = workersRef.getPendingTasks()[pendingCount]!;
            dataOffset = workersRef.getForkTable()[4 * index + 1]!;
            Atomics.sub(control, RefinementWorkers.PENDING_COUNT, 1);
            control[RefinementWorkers.RUNNING] = control[RefinementWorkers.RUNNING]! + 1;
        } else {
            workersRef.signalAll();
        }
        workersRef.unlock();
        if (index < 0) {
            return null;
        }

        // The elements of the task, in this thread
        const forkData = workersRef.getForkData();
        /// BORROW: result of `RefinementScheduler.candidatesOfKind`; valid in this function
        const candidatesListRef = this.candidatesOfKind(forkData[dataOffset]!);
        const position = [dataOffset + 1];
        /// BORROW: result of `GalerkinState.getElements`; valid in this function
        const elementsRef = this.galerkinStateRef.getElements();
        /// ARENA: result of `RefinementEvent.readElement`; valid in this function
        const receiverRef = RefinementEvent.readElement(forkData, position, elementsRef, subdivider);
        /// ARENA: result of `RefinementEvent.readElement`; valid in this function
        const sourceRef = RefinementEvent.readElement(forkData, position, elementsRef, subdivider);
        return new RefinementTask(null, receiverRef, sourceRef, candidatesListRef, index);
    }

    /** Called by a worker before running a chunk of items, which may fork */
    public startItems(): void {
        this.workersRef.lock();
        this.controlRef[RefinementWorkers.RUNNING] = this.controlRef[RefinementWorkers.RUNNING]! + 1;
        this.workersRef.unlock();
    }

    /** The forked task or chunk of items of the calling worker is done */
    public done(): void {
        /// BORROW: attribute `workersRef`; valid in this function
        const workersRef = this.workersRef;
        const control = this.controlRef;
        workersRef.lock();
        control[RefinementWorkers.RUNNING] = control[RefinementWorkers.RUNNING]! - 1;
        if (control[RefinementWorkers.RUNNING] === 0 && control[RefinementWorkers.PENDING_COUNT] === 0) {
            workersRef.signalAll();
        }
        workersRef.unlock();
    }

    /** The calling worker failed: the others stop */
    public fail(): void {
        /// BORROW: attribute `workersRef`; valid in this function
        const workersRef = this.workersRef;
        workersRef.lock();
        this.controlRef[RefinementWorkers.RUNNING] = this.controlRef[RefinementWorkers.RUNNING]! - 1;
        workersRef.getNextItem().set(this.numberOfItems);
        workersRef.fail();
        workersRef.signalAll();
        workersRef.unlock();
    }

    public hasFailed(): boolean {
        return this.workersRef.hasFailed();
    }

    /** After the workers ended (only its result is known) */
    /// OWN (return): new object read from the shared memory; the caller owns it
    public getForked(index: number): RefinementTask {
        const forkTable = this.workersRef.getForkTable();
        /// OWN: returned to the caller
        const task = new RefinementTask(null, null, null, null, index);
        task.setResult(forkTable[4 * index]!, forkTable[4 * index + 1]!, forkTable[4 * index + 2]!, false);
        return task;
    }
}

/**
An element whose interactions are refined in a parallel Jacobi iteration: its
tasks are numberOfItems consecutive ones from firstItem, in the order of its
interaction list when the iteration starts
*/
export class RefinementGroup {
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    private readonly elementRef: GalerkinElement;
    private readonly firstItem: number;
    private readonly numberOfItems: number;

    /// ARENA: `inElementRef`: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public constructor(inElementRef: GalerkinElement, inFirstItem: number, inNumberOfItems: number) {
        this.elementRef = inElementRef;
        this.firstItem = inFirstItem;
        this.numberOfItems = inNumberOfItems;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getElement(): GalerkinElement {
        return this.elementRef;
    }

    public getFirstItem(): number {
        return this.firstItem;
    }

    public getNumberOfItems(): number {
        return this.numberOfItems;
    }
}

/**
Mutable scratch of one thread of hierarchical refinement. The serial solver
uses the visibility workspace of the solver state, the solver's form factor and scratch
visibility workspaces and no record: light transport and interaction storage
are done at once. A parallel Jacobi thread has its own form factor and scratch
visibility (Z-visibility clustering only) scratch, a record receiving what is
to be done later in the serial order and the scheduler of the tasks.
Nothing is owned.
TypeScript: there is no subdivision lock. A parallel Jacobi thread subdivides
into a scratch element table of its own (GalerkinElement.UNCOMMITTED rows),
and its work links are rows of a scratch link table of its own, so that the
refinement phase writes nothing shared; dropUncommitted forgets them after
the phase. A thread uses the visibility workspace of its state (no other
thread uses it).
*/
export class RefinementWorkspace {
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it
    private readonly visibilityWorkspaceRef: GalerkinVisibilityWorkspace | null;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it
    private readonly formFactorWorkspaceRef: FormFactorWorkspace;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it
    private readonly scratchVisibilityWorkspaceRef: ScratchVisibilityWorkspace | null;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it
    private readonly recordRef: RefinementRecord | null;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it
    private readonly schedulerRef: RefinementScheduler | null;
    /// OWN: elements of the work not committed yet; released with this workspace
    private readonly scratchElements: GalerkinElementTable | null;
    /// OWN: links of the work not committed yet; released with this workspace
    private readonly scratchLinks: GalerkinLinkTable | null;
    /// ARENA: elements of the table of the state with children not committed yet
    private readonly uncommittedParents: GalerkinElement[] = [];
    private readonly subdivider: RefinementSubdivider;
    private readonly epsilon: number;

    /**
    @param inGalerkinStateRef the state whose tables the scratch tables extend
    (parallel Jacobi only: with a record), or null
    @param inEpsilon tolerance of the uncommitted subdivisions (TypeScript only:
    they are made by the subdivider callback of the event readers)
    */
    /// BORROW: `inVisibilityWorkspaceRef`: kept in attribute `visibilityWorkspaceRef`
    /// BORROW: `inFormFactorWorkspaceRef`: kept in attribute `formFactorWorkspaceRef`
    /// BORROW: `inScratchVisibilityWorkspaceRef`: kept in attribute `scratchVisibilityWorkspaceRef`
    /// BORROW: `inRecordRef`: kept in attribute `recordRef`
    /// BORROW: `inSchedulerRef`: kept in attribute `schedulerRef`
    /// BORROW: `inGalerkinStateRef`: valid during the call
    public constructor(
        inVisibilityWorkspaceRef: GalerkinVisibilityWorkspace | null,
        inFormFactorWorkspaceRef: FormFactorWorkspace,
        inScratchVisibilityWorkspaceRef: ScratchVisibilityWorkspace | null,
        inRecordRef: RefinementRecord | null,
        inSchedulerRef: RefinementScheduler | null,
        inGalerkinStateRef: GalerkinState | null,
        inEpsilon: number,
    ) {
        this.epsilon = inEpsilon;
        this.visibilityWorkspaceRef = inVisibilityWorkspaceRef;
        this.formFactorWorkspaceRef = inFormFactorWorkspaceRef;
        this.scratchVisibilityWorkspaceRef = inScratchVisibilityWorkspaceRef;
        this.recordRef = inRecordRef;
        this.schedulerRef = inSchedulerRef;
        if (inRecordRef !== null && inGalerkinStateRef !== null) {
            /// BORROW: result of `GalerkinState.getElements`; valid in this function
            const elementsRef = inGalerkinStateRef.getElements();
            this.scratchElements = new GalerkinElementTable(
                elementsRef.getCoefficientsPerElement(),
                HeapArrayAllocator.getInstance(),
                elementsRef,
            );
            this.scratchLinks = new GalerkinLinkTable(
                inGalerkinStateRef.getLinks().getCoefficientsPerLink(),
                this.scratchElements,
                HeapArrayAllocator.getInstance(),
            );
        } else {
            this.scratchElements = null;
            this.scratchLinks = null;
        }
        this.subdivider = (element: GalerkinElement): void => {
            this.subdivideUncommitted(element, this.epsilon);
        };
    }

    /// BORROW (return): attribute `visibilityWorkspaceRef`
    public getVisibilityWorkspace(): GalerkinVisibilityWorkspace | null {
        return this.visibilityWorkspaceRef;
    }

    /// BORROW (return): attribute `formFactorWorkspaceRef`
    public getFormFactorWorkspace(): FormFactorWorkspace {
        return this.formFactorWorkspaceRef;
    }

    /** null unless the clustering strategy is Z-visibility */
    /// BORROW (return): attribute `scratchVisibilityWorkspaceRef`
    public getScratchVisibilityWorkspace(): ScratchVisibilityWorkspace | null {
        return this.scratchVisibilityWorkspaceRef;
    }

    /** null for the serial solver */
    /// BORROW (return): attribute `recordRef`
    public getRecord(): RefinementRecord | null {
        return this.recordRef;
    }

    /** null for the serial solver */
    /// BORROW (return): attribute `schedulerRef`
    public getScheduler(): RefinementScheduler | null {
        return this.schedulerRef;
    }

    /** Subdivides an element of a forked task uncommitted, in this thread */
    public getSubdivider(): RefinementSubdivider {
        return this.subdivider;
    }

    /**
    A cleared work link (refineSubInteraction): a row of the scratch link table
    of a parallel Jacobi thread, else of the state's link table; give it back
    with Interaction.releaseWork
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    /// ARENA (return): result of `GalerkinLinkTable.allocate`, result of `Interaction.createWork`
    public createWorkLink(galerkinStateRef: GalerkinState): Interaction {
        if (this.scratchLinks !== null) {
            return this.scratchLinks.allocate();
        }
        return Interaction.createWork(galerkinStateRef);
    }

    /**
    Regular subdivision of an element during a parallel Jacobi refinement
    phase: the new children are UNCOMMITTED rows of the scratch table of this
    thread (only the handle of the element points at them), until the commit
    makes the committed ones
    */
    /// ARENA: `elementRef`: kept in attribute `uncommittedParents`
    public subdivideUncommitted(elementRef: GalerkinElement, epsilon: number): void {
        if (elementRef.getRegularSubElements() !== null) {
            return;
        }
        elementRef.regularSubDivideUncommitted(this.scratchElements!, epsilon);
        this.uncommittedParents.push(elementRef);
    }

    /** After the refinement phase: the elements forget their uncommitted children */
    public dropUncommitted(): void {
        for (let i = 0; i < this.uncommittedParents.length; i++) {
            this.uncommittedParents[i]!.forgetRegularSubElements();
        }
        this.uncommittedParents.length = 0;
    }
}
