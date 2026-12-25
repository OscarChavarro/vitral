#ifndef __REFINEMENT_WORKSPACE__
#define __REFINEMENT_WORKSPACE__

#include "java/util/ArrayList.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/util/concurrent/locks/Condition.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class GalerkinElement;
class Interaction;
class GalerkinCandidateList;
class ScratchVisibilityWorkspace;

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
class RefinementEvent {
  public:
    enum Kind {
        SUBDIVISION,
        NODES_TOO_CLOSE,
        LINK,
        FORK
    };

  private:
    /// ARENA: `inReceiverRef`, `inSourceRef`: element of the `GalerkinElementTable` of the state;
    /// deleted with its tree by the solver.
    /// ARENA: `inLinkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    RefinementEvent(
        Kind inKind,
        const GalerkinElement *inReceiverRef,
        const GalerkinElement *inSourceRef,
        Interaction *inLinkRef,
        long int inTask);

    Kind kind;
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    const GalerkinElement *receiverRef;
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    const GalerkinElement *sourceRef;
    /// ARENA: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    Interaction *linkRef;
    long int task;

  public:

    RefinementEvent();

    /// ARENA: `elementRef`: element of the `GalerkinElementTable` of the state; deleted with its
    /// tree by the solver.
    static RefinementEvent
    subdivision(GalerkinElement *elementRef);

    /// ARENA: `receiverRef`, `sourceRef`: element of the `GalerkinElementTable` of the state;
    /// deleted with its tree by the solver.
    static RefinementEvent
    nodesTooClose(const GalerkinElement *receiverRef, const GalerkinElement *sourceRef);

    /// ARENA: `linkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    static RefinementEvent
    newLink(Interaction *linkRef);

    static RefinementEvent
    fork(long int task);

    Kind getKind() const;

    /** The subdivided element, or the receiver of the warning */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    const GalerkinElement *getReceiver() const;
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    const GalerkinElement *getSource() const;
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    Interaction *getLink() const;
    long int getTask() const;
};

inline
RefinementEvent::RefinementEvent() : kind(LINK), receiverRef(nullptr), sourceRef(nullptr), linkRef(nullptr), task(0) {
}

inline RefinementEvent
RefinementEvent::subdivision(GalerkinElement *elementRef) {
    return RefinementEvent(SUBDIVISION, elementRef, nullptr, nullptr, 0);
}

inline RefinementEvent
RefinementEvent::nodesTooClose(const GalerkinElement *receiverRef, const GalerkinElement *sourceRef) {
    return RefinementEvent(NODES_TOO_CLOSE, receiverRef, sourceRef, nullptr, 0);
}

inline RefinementEvent
RefinementEvent::newLink(Interaction *linkRef) {
    return RefinementEvent(LINK, nullptr, nullptr, linkRef, 0);
}

inline RefinementEvent
RefinementEvent::fork(long int task) {
    return RefinementEvent(FORK, nullptr, nullptr, nullptr, task);
}

inline RefinementEvent::Kind
RefinementEvent::getKind() const {
    return kind;
}

inline const GalerkinElement *
RefinementEvent::getReceiver() const {
    return receiverRef;
}

inline const GalerkinElement *
RefinementEvent::getSource() const {
    return sourceRef;
}

inline Interaction *
RefinementEvent::getLink() const {
    return linkRef;
}

inline long int
RefinementEvent::getTask() const {
    return task;
}

inline
RefinementEvent::RefinementEvent(
    Kind inKind,
    const GalerkinElement *inReceiverRef,
    const GalerkinElement *inSourceRef,
    Interaction *inLinkRef,
    long int inTask) : kind(inKind), receiverRef(inReceiverRef), sourceRef(inSourceRef), linkRef(inLinkRef), task(inTask) {
}

/**
The events of the interactions refined by one worker, in the order in which
the worker refined them
*/
class RefinementRecord {
  private:
    java::ArrayList<RefinementEvent> events;
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    java::ArrayList<const GalerkinElement *> nodesTooClose;

    // Not copyable: declared, not defined
    RefinementRecord(const RefinementRecord &);
    RefinementRecord &operator=(const RefinementRecord &);

  public:
    RefinementRecord();

    /// BORROW (return): address of `events`; never deleted by the caller.
    java::ArrayList<RefinementEvent> *getEvents();

    /** Pairs of the "nodes too close" warnings not yet turned into events */
    /// BORROW (return): address of `nodesTooClose`; never deleted by the caller.
    java::ArrayList<const GalerkinElement *> *getNodesTooClose();
};

inline
RefinementRecord::RefinementRecord() : events(), nodesTooClose() {
}

inline java::ArrayList<RefinementEvent> *
RefinementRecord::getEvents() {
    return &events;
}

inline java::ArrayList<const GalerkinElement *> *
RefinementRecord::getNodesTooClose() {
    return &nodesTooClose;
}

/**
A task of a parallel Jacobi iteration: one interaction of an element list
(refined as refineInteraction does), or a sub-interaction between two
elements forked by a subdivision (refined as refineSubInteraction does). Once
run by a worker, the result: whether a top-level interaction was refined
(replaced by the links of its events) and the range [firstEvent, endEvent) of
its events in the record of that worker
*/
class RefinementTask {
  private:
    /// ARENA: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    Interaction *interactionRef;
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    GalerkinElement *receiverRef;
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    GalerkinElement *sourceRef;
    /// BORROW: candidate list of the state; valid during the iteration; never deleted here.
    const GalerkinCandidateList *candidatesListRef;
    int worker;
    long int firstEvent;
    long int endEvent;
    bool refined;

    // Not copyable: declared, not defined
    RefinementTask(const RefinementTask &);
    RefinementTask &operator=(const RefinementTask &);

  public:
    /// ARENA: `inInteractionRef`: link of the `GalerkinLinkTable` of the state; its row is given
    /// back with `Interaction::release`.
    explicit RefinementTask(Interaction *inInteractionRef);

    /// ARENA: `inReceiverRef`, `inSourceRef`: element of the `GalerkinElementTable` of the state;
    /// deleted with its tree by the solver.
    /// BORROW: `inCandidatesListRef`: kept in attribute `candidatesListRef` (see its owner); never
    /// deleted here.
    RefinementTask(
        GalerkinElement *inReceiverRef,
        GalerkinElement *inSourceRef,
        const GalerkinCandidateList *inCandidatesListRef);

    /** nullptr for a sub-interaction */
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    Interaction *getInteraction() const;
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *getReceiver() const;
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *getSource() const;
    /// BORROW (return): attribute `candidatesListRef`; never deleted by the caller.
    const GalerkinCandidateList *getCandidatesList() const;
    int getWorker() const;
    long int getFirstEvent() const;
    long int getEndEvent() const;
    bool isRefined() const;

    void
    setResult(int inWorker, long int inFirstEvent, long int inEndEvent, bool inRefined);
};

inline
RefinementTask::RefinementTask(Interaction *inInteractionRef) : interactionRef(inInteractionRef), receiverRef(nullptr), sourceRef(nullptr), candidatesListRef(nullptr), worker(-1), firstEvent(0), endEvent(0), refined(false) {
}

inline
RefinementTask::RefinementTask(
    GalerkinElement *inReceiverRef,
    GalerkinElement *inSourceRef,
    const GalerkinCandidateList *inCandidatesListRef) : interactionRef(nullptr), receiverRef(inReceiverRef), sourceRef(inSourceRef), candidatesListRef(inCandidatesListRef), worker(-1), firstEvent(0), endEvent(0), refined(false) {
}

inline Interaction *
RefinementTask::getInteraction() const {
    return interactionRef;
}

inline GalerkinElement *
RefinementTask::getReceiver() const {
    return receiverRef;
}

inline GalerkinElement *
RefinementTask::getSource() const {
    return sourceRef;
}

inline const GalerkinCandidateList *
RefinementTask::getCandidatesList() const {
    return candidatesListRef;
}

inline int
RefinementTask::getWorker() const {
    return worker;
}

inline long int
RefinementTask::getFirstEvent() const {
    return firstEvent;
}

inline long int
RefinementTask::getEndEvent() const {
    return endEvent;
}

inline bool
RefinementTask::isRefined() const {
    return refined;
}

inline void
RefinementTask::setResult(int inWorker, long int inFirstEvent, long int inEndEvent, bool inRefined) {
    worker = inWorker;
    firstEvent = inFirstEvent;
    endEvent = inEndEvent;
    refined = inRefined;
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
*/
class RefinementScheduler {
  private:
    /// OWN: deleted in `RefinementScheduler::~RefinementScheduler`.
    java::ArrayList<RefinementTask *> *items;
    long int numberOfItems;
    java::AtomicLong nextItem;
    long int chunk;
    java::ReentrantLock lock;
    /// OWN: deleted in `RefinementScheduler::~RefinementScheduler`.
    java::Condition *condition; // Of lock, owned
    /// OWN: elements deleted in `RefinementScheduler::~RefinementScheduler`.
    java::ArrayList<RefinementTask *> forked;
    java::ArrayList<int> pending; // Indices of forked tasks (int: ArrayList<long>::remove would be ambiguous)
    java::AtomicLong pendingCount;
    long int running;
    bool failed;
    long int forkThreshold;

    // Not copyable: declared, not defined
    RefinementScheduler(const RefinementScheduler &);
    RefinementScheduler &operator=(const RefinementScheduler &);

  public:
    /**
    @param inItems the items; owned from now on
    @param inChunk number of items handed out at once
    @param inForkThreshold sub-interactions are forked while fewer tasks wait
    */
    /// OWN: `inItems`: list and its tasks; ownership passes to this scheduler; deleted in the
    /// destructor.
    RefinementScheduler(java::ArrayList<RefinementTask *> *inItems, long int inChunk, long int inForkThreshold);

    ~RefinementScheduler();

    /**
    Hands out the next chunk of items, [*first, *end)
    @return false when all items were handed out
    */
    /// BORROW: `firstRef`, `endRef`: valid during the call; never deleted here.
    bool
    takeItems(long int *firstRef, long int *endRef);

    /// BORROW (return): element of `items`; never deleted by the caller.
    RefinementTask *getItem(long int index) const;

    bool
    wantsMoreTasks() const;

    /**
    @return the index of the new forked task
    */
    /// OWN: `task`: ownership passes to `forked`; deleted in the destructor.
    long int
    fork(RefinementTask *task);

    /**
    Takes a forked task, waiting for one while other tasks run (call it once
    all items were handed out, and done() after running the task)
    @return the task, or nullptr when all are done (or a worker failed)
    */
    /// BORROW (return): local `taskRef`; never deleted by the caller.
    RefinementTask *
    takeForked();

    /** Called by a worker before running a chunk of items, which may fork */
    void
    startItems();

    /** The forked task or chunk of items of the calling worker is done */
    void
    done();

    /** The calling worker failed: the others stop */
    void
    fail();

    bool hasFailed() const;

    /** After the workers ended */
    /// BORROW (return): element of `forked`; never deleted by the caller.
    const RefinementTask *getForked(long int index) const;
};

inline
RefinementScheduler::RefinementScheduler(java::ArrayList<RefinementTask *> *inItems, long int inChunk, long int inForkThreshold) : items(inItems), numberOfItems(inItems->size()), nextItem(0), chunk(inChunk), lock(), condition(lock.newCondition()), forked(), pending(), pendingCount(0), running(0), failed(false), forkThreshold(inForkThreshold) {
}

inline
RefinementScheduler::~RefinementScheduler() {
    for ( long int i = 0; i < items->size(); i++ ) {
        delete items->get(i);
    }
    delete items;
    for ( long int i = 0; i < forked.size(); i++ ) {
        delete forked.get(i);
    }
    delete condition;
}

inline bool
RefinementScheduler::takeItems(long int *firstRef, long int *endRef) {
    if ( nextItem.get() >= numberOfItems ) {
        return false;
    }
    const long int start = nextItem.getAndAdd(chunk);
    if ( start >= numberOfItems ) {
        return false;
    }
    *firstRef = start;
    *endRef = start + chunk < numberOfItems ? start + chunk : numberOfItems;
    return true;
}

inline RefinementTask *
RefinementScheduler::getItem(long int index) const {
    return items->get(index);
}

inline bool
RefinementScheduler::wantsMoreTasks() const {
    return nextItem.get() >= numberOfItems && pendingCount.get() < forkThreshold;
}

inline long int
RefinementScheduler::fork(RefinementTask *task) {
    lock.lock();
    const long int index = forked.size();
    forked.add(task);
    pending.add(static_cast<int>(index));
    pendingCount.incrementAndGet();
    condition->signal();
    lock.unlock();
    return index;
}

inline RefinementTask *
RefinementScheduler::takeForked() {
    lock.lock();
    while ( pending.isEmpty() && running > 0 && !failed ) {
        condition->await();
    }
    /// BORROW: element of `forked`; valid in this function; never deleted here.
    RefinementTask *taskRef = nullptr;
    if ( !pending.isEmpty() && !failed ) {
        taskRef = forked.get(pending.get(pending.size() - 1));
        pending.remove(pending.size() - 1);
        pendingCount.decrementAndGet();
        running++;
    } else {
        condition->signalAll();
    }
    lock.unlock();
    return taskRef;
}

inline void
RefinementScheduler::startItems() {
    lock.lock();
    running++;
    lock.unlock();
}

inline void
RefinementScheduler::done() {
    lock.lock();
    running--;
    if ( running == 0 && pending.isEmpty() ) {
        condition->signalAll();
    }
    lock.unlock();
}

inline void
RefinementScheduler::fail() {
    lock.lock();
    running--;
    failed = true;
    nextItem.set(numberOfItems);
    condition->signalAll();
    lock.unlock();
}

inline bool
RefinementScheduler::hasFailed() const {
    return failed;
}

inline const RefinementTask *
RefinementScheduler::getForked(long int index) const {
    return forked.get(index);
}

/**
An element whose interactions are refined in a parallel Jacobi iteration: its
tasks are numberOfItems consecutive ones from firstItem, in the order of its
interaction list when the iteration starts
*/
class RefinementGroup {
  private:
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    const GalerkinElement *elementRef;
    long int firstItem;
    long int numberOfItems;

  public:
    RefinementGroup();
    /// ARENA: `inElementRef`: element of the `GalerkinElementTable` of the state; deleted with its
    /// tree by the solver.
    RefinementGroup(const GalerkinElement *inElementRef, long int inFirstItem, long int inNumberOfItems);

    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    const GalerkinElement *getElement() const;
    long int getFirstItem() const;
    long int getNumberOfItems() const;
};

inline
RefinementGroup::RefinementGroup() : elementRef(nullptr), firstItem(0), numberOfItems(0) {
}

inline
RefinementGroup::RefinementGroup(const GalerkinElement *inElementRef, long int inFirstItem, long int inNumberOfItems) : elementRef(inElementRef), firstItem(inFirstItem), numberOfItems(inNumberOfItems) {
}

inline const GalerkinElement *
RefinementGroup::getElement() const {
    return elementRef;
}

inline long int
RefinementGroup::getFirstItem() const {
    return firstItem;
}

inline long int
RefinementGroup::getNumberOfItems() const {
    return numberOfItems;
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
class RefinementWorkspace {
  private:
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it; never
    /// deleted here.
    GalerkinVisibilityWorkspace *visibilityWorkspaceRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it; never
    /// deleted here.
    FormFactorWorkspace *formFactorWorkspaceRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it; never
    /// deleted here.
    ScratchVisibilityWorkspace *scratchVisibilityWorkspaceRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it; never
    /// deleted here.
    RefinementRecord *recordRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it; never
    /// deleted here.
    java::ReentrantLock *subdivisionLockRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it; never
    /// deleted here.
    RefinementScheduler *schedulerRef;

  public:
    /// BORROW: `inVisibilityWorkspaceRef`: kept in attribute `visibilityWorkspaceRef` (see its
    /// owner); never deleted here.
    /// BORROW: `inFormFactorWorkspaceRef`: kept in attribute `formFactorWorkspaceRef` (see its
    /// owner); never deleted here.
    /// BORROW: `inScratchVisibilityWorkspaceRef`: kept in attribute `scratchVisibilityWorkspaceRef`
    /// (see its owner); never deleted here.
    /// BORROW: `inRecordRef`: kept in attribute `recordRef` (see its owner); never deleted here.
    /// BORROW: `inSubdivisionLockRef`: kept in attribute `subdivisionLockRef` (see its owner);
    /// never deleted here.
    /// BORROW: `inSchedulerRef`: kept in attribute `schedulerRef` (see its owner); never deleted
    /// here.
    RefinementWorkspace(
        GalerkinVisibilityWorkspace *inVisibilityWorkspaceRef,
        FormFactorWorkspace *inFormFactorWorkspaceRef,
        ScratchVisibilityWorkspace *inScratchVisibilityWorkspaceRef,
        RefinementRecord *inRecordRef,
        java::ReentrantLock *inSubdivisionLockRef,
        RefinementScheduler *inSchedulerRef);

    /// BORROW (return): attribute `visibilityWorkspaceRef`; never deleted by the caller.
    GalerkinVisibilityWorkspace *getVisibilityWorkspace() const;
    /// BORROW (return): attribute `formFactorWorkspaceRef`; never deleted by the caller.
    FormFactorWorkspace *getFormFactorWorkspace() const;

    /** nullptr unless the clustering strategy is Z-visibility */
    /// BORROW (return): attribute `scratchVisibilityWorkspaceRef`; never deleted by the caller.
    ScratchVisibilityWorkspace *getScratchVisibilityWorkspace() const;

    /** nullptr for the serial solver */
    /// BORROW (return): attribute `recordRef`; never deleted by the caller.
    RefinementRecord *getRecord() const;

    /** nullptr for the serial solver */
    /// BORROW (return): attribute `subdivisionLockRef`; never deleted by the caller.
    java::ReentrantLock *getSubdivisionLock() const;

    /** nullptr for the serial solver */
    /// BORROW (return): attribute `schedulerRef`; never deleted by the caller.
    RefinementScheduler *getScheduler() const;
};

inline
RefinementWorkspace::RefinementWorkspace(
    GalerkinVisibilityWorkspace *inVisibilityWorkspaceRef,
    FormFactorWorkspace *inFormFactorWorkspaceRef,
    ScratchVisibilityWorkspace *inScratchVisibilityWorkspaceRef,
    RefinementRecord *inRecordRef,
    java::ReentrantLock *inSubdivisionLockRef,
    RefinementScheduler *inSchedulerRef) : visibilityWorkspaceRef(inVisibilityWorkspaceRef), formFactorWorkspaceRef(inFormFactorWorkspaceRef), scratchVisibilityWorkspaceRef(inScratchVisibilityWorkspaceRef), recordRef(inRecordRef), subdivisionLockRef(inSubdivisionLockRef), schedulerRef(inSchedulerRef) {
}

inline GalerkinVisibilityWorkspace *
RefinementWorkspace::getVisibilityWorkspace() const {
    return visibilityWorkspaceRef;
}

inline FormFactorWorkspace *
RefinementWorkspace::getFormFactorWorkspace() const {
    return formFactorWorkspaceRef;
}

inline ScratchVisibilityWorkspace *
RefinementWorkspace::getScratchVisibilityWorkspace() const {
    return scratchVisibilityWorkspaceRef;
}

inline RefinementRecord *
RefinementWorkspace::getRecord() const {
    return recordRef;
}

inline java::ReentrantLock *
RefinementWorkspace::getSubdivisionLock() const {
    return subdivisionLockRef;
}

inline RefinementScheduler *
RefinementWorkspace::getScheduler() const {
    return schedulerRef;
}

#endif
