package vsdk.toolkit.render.globalIllumination.galerkin.refinement;

import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.locks.Condition;
import java.util.concurrent.locks.ReentrantLock;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.FormFactorWorkspace;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.ScratchVisibilityWorkspace;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinCandidateList;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;

/*
The classes of the C++ header RefinementWorkspace.h, kept in one file as
there: RefinementWorkspace, public in the package, and its helpers
RefinementEvent, RefinementRecord, RefinementTask, RefinementScheduler and
RefinementGroup, package private.
*/

/**
What the refinement of one interaction did to shared state, recorded by a
parallel Jacobi worker instead of being done at once, so that it can be done
later in the serial order:
- SUBDIVISION: the element was regularly subdivided (or already was); its new
  children get their ids when the event is committed
- NODES_TOO_CLOSE: the "nodes too close" warning for the receiver and source
- LINK: a refined interaction, created by the worker but not yet counted, to
  store with its receiver and transport light over
- FORK: the refinement of a sub-interaction left to another task (by its index
  in the scheduler); the events of that task go here
*/
final class RefinementEvent {
    enum Kind {
        SUBDIVISION,
        NODES_TOO_CLOSE,
        LINK,
        FORK
    }

    private final Kind kind;
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver.
    private final GalerkinElement receiverRef;
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver.
    private final GalerkinElement sourceRef;
    /// ARENA: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    private final Interaction linkRef;
    private final long task;

    /// ARENA: `inReceiverRef`, `inSourceRef`: element of the `GalerkinElementTable` of the state;
    /// released with its tree by the solver.
    /// ARENA: `inLinkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    private RefinementEvent(
        Kind inKind,
        GalerkinElement inReceiverRef,
        GalerkinElement inSourceRef,
        Interaction inLinkRef,
        long inTask)
    {
        kind = inKind;
        receiverRef = inReceiverRef;
        sourceRef = inSourceRef;
        linkRef = inLinkRef;
        task = inTask;
    }

    /// ARENA: `elementRef`: element of the `GalerkinElementTable` of the state; released with its
    /// tree by the solver.
    static RefinementEvent subdivision(GalerkinElement elementRef) {
        return new RefinementEvent(Kind.SUBDIVISION, elementRef, null, null, 0);
    }

    /// ARENA: `receiverRef`, `sourceRef`: element of the `GalerkinElementTable` of the state;
    /// released with its tree by the solver.
    static RefinementEvent nodesTooClose(GalerkinElement receiverRef, GalerkinElement sourceRef) {
        return new RefinementEvent(Kind.NODES_TOO_CLOSE, receiverRef, sourceRef, null, 0);
    }

    /// ARENA: `linkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    static RefinementEvent newLink(Interaction linkRef) {
        return new RefinementEvent(Kind.LINK, null, null, linkRef, 0);
    }

    static RefinementEvent fork(long task) {
        return new RefinementEvent(Kind.FORK, null, null, null, task);
    }

    Kind getKind() {
        return kind;
    }

    /** The subdivided element, or the receiver of the warning */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    GalerkinElement getReceiver() {
        return receiverRef;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    GalerkinElement getSource() {
        return sourceRef;
    }

    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    Interaction getLink() {
        return linkRef;
    }

    long getTask() {
        return task;
    }
}

/**
The events of the interactions refined by one worker, in the order in which
the worker refined them
*/
final class RefinementRecord {
    private final ArrayList<RefinementEvent> events = new ArrayList<>();
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver.
    private final ArrayList<GalerkinElement> nodesTooClose = new ArrayList<>();

    /// BORROW (return): attribute `events`.
    ArrayList<RefinementEvent> getEvents() {
        return events;
    }

    /** Pairs of the "nodes too close" warnings not yet turned into events */
    /// BORROW (return): attribute `nodesTooClose`.
    ArrayList<GalerkinElement> getNodesTooClose() {
        return nodesTooClose;
    }
}

/**
A task of a parallel Jacobi iteration: one interaction of an element list
(refined as refineInteraction does), or a sub-interaction between two
elements forked by a subdivision (refined as refineSubInteraction does). Once
run by a worker, the result: whether a top-level interaction was refined
(replaced by the links of its events) and the range [firstEvent, endEvent) of
its events in the record of that worker
*/
final class RefinementTask {
    /// ARENA: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    private final Interaction interactionRef;
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver.
    private final GalerkinElement receiverRef;
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver.
    private final GalerkinElement sourceRef;
    /// BORROW: candidate list of the state; valid during the iteration.
    private final GalerkinCandidateList candidatesListRef;
    private int worker;
    private long firstEvent;
    private long endEvent;
    private boolean refined;

    /// ARENA: `inInteractionRef`: link of the `GalerkinLinkTable` of the state; its row is given
    /// back with `Interaction.release`.
    RefinementTask(Interaction inInteractionRef) {
        interactionRef = inInteractionRef;
        receiverRef = null;
        sourceRef = null;
        candidatesListRef = null;
        worker = -1;
        firstEvent = 0;
        endEvent = 0;
        refined = false;
    }

    /// ARENA: `inReceiverRef`, `inSourceRef`: element of the `GalerkinElementTable` of the state;
    /// released with its tree by the solver.
    /// BORROW: `inCandidatesListRef`: kept in attribute `candidatesListRef` (see its owner).
    RefinementTask(
        GalerkinElement inReceiverRef,
        GalerkinElement inSourceRef,
        GalerkinCandidateList inCandidatesListRef)
    {
        interactionRef = null;
        receiverRef = inReceiverRef;
        sourceRef = inSourceRef;
        candidatesListRef = inCandidatesListRef;
        worker = -1;
        firstEvent = 0;
        endEvent = 0;
        refined = false;
    }

    /** null for a sub-interaction */
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    Interaction getInteraction() {
        return interactionRef;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    GalerkinElement getReceiver() {
        return receiverRef;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    GalerkinElement getSource() {
        return sourceRef;
    }

    /// BORROW (return): attribute `candidatesListRef`.
    GalerkinCandidateList getCandidatesList() {
        return candidatesListRef;
    }

    int getWorker() {
        return worker;
    }

    long getFirstEvent() {
        return firstEvent;
    }

    long getEndEvent() {
        return endEvent;
    }

    boolean isRefined() {
        return refined;
    }

    void setResult(int inWorker, long inFirstEvent, long inEndEvent, boolean inRefined) {
        worker = inWorker;
        firstEvent = inFirstEvent;
        endEvent = inEndEvent;
        refined = inRefined;
    }
}

/**
The tasks of a parallel Jacobi iteration. The items (interactions of the
element lists, fixed before the workers start) are handed out in chunks
through an atomic counter, without locking; the sub-interactions forked by
subdivisions go to a locked stack. Subdivisions fork only once the items are
all handed out, while few forked tasks wait, so that the many cheap items of
the late iterations cost no lock, and the few expensive ones of the early
iterations are shared. Workers end when no item is left, no forked task waits
and none runs (a running task may fork more). Owns its tasks.
The results a worker sets in its tasks are read by the commit after the
workers are joined (Thread.join orders them before it).
*/
final class RefinementScheduler {
    /// OWN: part of this object; released with it.
    private final ArrayList<RefinementTask> items;
    private final long numberOfItems;
    private final AtomicLong nextItem;
    private final long chunk;
    private final ReentrantLock lock;
    /// OWN: part of this object; released with it.
    private final Condition condition;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<RefinementTask> forked;
    private final ArrayList<Integer> pending; // Indices of forked tasks
    private final AtomicLong pendingCount;
    private long running;
    private boolean failed;
    private final long forkThreshold;

    /**
    @param inItems the items; owned from now on
    @param inChunk number of items handed out at once
    @param inForkThreshold sub-interactions are forked while fewer tasks wait
    */
    /// OWN: `inItems`: list and its tasks; ownership passes to this scheduler; released with it.
    RefinementScheduler(ArrayList<RefinementTask> inItems, long inChunk, long inForkThreshold) {
        items = inItems;
        numberOfItems = inItems.size();
        nextItem = new AtomicLong(0);
        chunk = inChunk;
        lock = new ReentrantLock();
        condition = lock.newCondition();
        forked = new ArrayList<>();
        pending = new ArrayList<>();
        pendingCount = new AtomicLong(0);
        running = 0;
        failed = false;
        forkThreshold = inForkThreshold;
    }

    /**
    Hands out the next chunk of items, [range[0], range[1])
    @return false when all items were handed out
    */
    boolean takeItems(long[] range) {
        if ( nextItem.get() >= numberOfItems ) {
            return false;
        }
        final long start = nextItem.getAndAdd(chunk);
        if ( start >= numberOfItems ) {
            return false;
        }
        range[0] = start;
        range[1] = start + chunk < numberOfItems ? start + chunk : numberOfItems;
        return true;
    }

    /// BORROW (return): element of `items`.
    RefinementTask getItem(long index) {
        return items.get((int)index);
    }

    boolean wantsMoreTasks() {
        return nextItem.get() >= numberOfItems && pendingCount.get() < forkThreshold;
    }

    /**
    @return the index of the new forked task
    */
    /// OWN: `task`: ownership passes to `forked`; released with this object.
    long fork(RefinementTask task) {
        lock.lock();
        try {
            final long index = forked.size();
            forked.add(task);
            pending.add((int)index);
            pendingCount.incrementAndGet();
            condition.signal();
            return index;
        }
        finally {
            lock.unlock();
        }
    }

    /**
    Takes a forked task, waiting for one while other tasks run (call it once
    all items were handed out, and done() after running the task)
    @return the task, or null when all are done (or a worker failed)
    */
    /// BORROW (return): local `taskRef`.
    RefinementTask takeForked() {
        lock.lock();
        try {
            while ( pending.isEmpty() && running > 0 && !failed ) {
                condition.awaitUninterruptibly();
            }
            /// BORROW: element of `forked`; valid in this method.
            RefinementTask taskRef = null;
            if ( !pending.isEmpty() && !failed ) {
                taskRef = forked.get(pending.get(pending.size() - 1));
                pending.remove(pending.size() - 1);
                pendingCount.decrementAndGet();
                running++;
            }
            else {
                condition.signalAll();
            }
            return taskRef;
        }
        finally {
            lock.unlock();
        }
    }

    /** Called by a worker before running a chunk of items, which may fork */
    void startItems() {
        lock.lock();
        try {
            running++;
        }
        finally {
            lock.unlock();
        }
    }

    /** The forked task or chunk of items of the calling worker is done */
    void done() {
        lock.lock();
        try {
            running--;
            if ( running == 0 && pending.isEmpty() ) {
                condition.signalAll();
            }
        }
        finally {
            lock.unlock();
        }
    }

    /** The calling worker failed: the others stop */
    void fail() {
        lock.lock();
        try {
            running--;
            failed = true;
            nextItem.set(numberOfItems);
            condition.signalAll();
        }
        finally {
            lock.unlock();
        }
    }

    boolean hasFailed() {
        lock.lock();
        try {
            return failed;
        }
        finally {
            lock.unlock();
        }
    }

    /** After the workers ended */
    /// BORROW (return): element of `forked`.
    RefinementTask getForked(long index) {
        return forked.get((int)index);
    }
}

/**
An element whose interactions are refined in a parallel Jacobi iteration: its
tasks are numberOfItems consecutive ones from firstItem, in the order of its
interaction list when the iteration starts
*/
final class RefinementGroup {
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver.
    private final GalerkinElement elementRef;
    private final long firstItem;
    private final long numberOfItems;

    /// ARENA: `inElementRef`: element of the `GalerkinElementTable` of the state; released with its
    /// tree by the solver.
    RefinementGroup(GalerkinElement inElementRef, long inFirstItem, long inNumberOfItems) {
        elementRef = inElementRef;
        firstItem = inFirstItem;
        numberOfItems = inNumberOfItems;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    GalerkinElement getElement() {
        return elementRef;
    }

    long getFirstItem() {
        return firstItem;
    }

    long getNumberOfItems() {
        return numberOfItems;
    }
}

/**
Mutable scratch of one thread of hierarchical refinement. The serial solver
uses the visibility workspace of the solver state, the solver's form factor and scratch
visibility workspaces and no record: light transport and interaction storage
are done at once. A parallel Jacobi worker has its own visibility, form factor,
scratch visibility (Z-visibility clustering only) workspaces, a record
receiving what is to be done later in the serial order, the lock shared
by the workers for regular subdivision and the scheduler of their tasks.
Nothing is owned.
*/
public final class RefinementWorkspace {
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it.
    private final GalerkinVisibilityWorkspace visibilityWorkspaceRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it.
    private final FormFactorWorkspace formFactorWorkspaceRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it.
    private final ScratchVisibilityWorkspace scratchVisibilityWorkspaceRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it.
    private final RefinementRecord recordRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it.
    private final ReentrantLock subdivisionLockRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it.
    private final RefinementScheduler schedulerRef;

    /// BORROW: `inVisibilityWorkspaceRef`: kept in attribute `visibilityWorkspaceRef` (see its
    /// owner).
    /// BORROW: `inFormFactorWorkspaceRef`: kept in attribute `formFactorWorkspaceRef` (see its
    /// owner).
    /// BORROW: `inScratchVisibilityWorkspaceRef`: kept in attribute `scratchVisibilityWorkspaceRef`
    /// (see its owner).
    /// BORROW: `inRecordRef`: kept in attribute `recordRef` (see its owner).
    /// BORROW: `inSubdivisionLockRef`: kept in attribute `subdivisionLockRef` (see its owner).
    /// BORROW: `inSchedulerRef`: kept in attribute `schedulerRef` (see its owner).
    RefinementWorkspace(
        GalerkinVisibilityWorkspace inVisibilityWorkspaceRef,
        FormFactorWorkspace inFormFactorWorkspaceRef,
        ScratchVisibilityWorkspace inScratchVisibilityWorkspaceRef,
        RefinementRecord inRecordRef,
        ReentrantLock inSubdivisionLockRef,
        RefinementScheduler inSchedulerRef)
    {
        visibilityWorkspaceRef = inVisibilityWorkspaceRef;
        formFactorWorkspaceRef = inFormFactorWorkspaceRef;
        scratchVisibilityWorkspaceRef = inScratchVisibilityWorkspaceRef;
        recordRef = inRecordRef;
        subdivisionLockRef = inSubdivisionLockRef;
        schedulerRef = inSchedulerRef;
    }

    /// BORROW (return): attribute `visibilityWorkspaceRef`.
    GalerkinVisibilityWorkspace getVisibilityWorkspace() {
        return visibilityWorkspaceRef;
    }

    /// BORROW (return): attribute `formFactorWorkspaceRef`.
    FormFactorWorkspace getFormFactorWorkspace() {
        return formFactorWorkspaceRef;
    }

    /** null unless the clustering strategy is Z-visibility */
    /// BORROW (return): attribute `scratchVisibilityWorkspaceRef`.
    ScratchVisibilityWorkspace getScratchVisibilityWorkspace() {
        return scratchVisibilityWorkspaceRef;
    }

    /** null for the serial solver */
    /// BORROW (return): attribute `recordRef`.
    RefinementRecord getRecord() {
        return recordRef;
    }

    /** null for the serial solver */
    /// BORROW (return): attribute `subdivisionLockRef`.
    ReentrantLock getSubdivisionLock() {
        return subdivisionLockRef;
    }

    /** null for the serial solver */
    /// BORROW (return): attribute `schedulerRef`.
    RefinementScheduler getScheduler() {
        return schedulerRef;
    }
}
