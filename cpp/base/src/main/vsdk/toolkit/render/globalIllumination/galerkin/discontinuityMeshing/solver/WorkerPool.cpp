#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerPool.h"

WorkerPool::Task::~Task() {
}

WorkerPool::PoolThread::PoolThread(WorkerPool *inPoolRef, int inWorker):
    java::Runnable(),
    poolRef(inPoolRef),
    worker(inWorker)
{
}

void
WorkerPool::PoolThread::run() {
    poolRef->serve(worker);
}

WorkerPool::WorkerPool(int inNumberOfWorkers):
    numberOfWorkers(inNumberOfWorkers < 1 ? 1 : inNumberOfWorkers),
    lock(),
    workAvailable(nullptr),
    workDone(nullptr),
    runnables(),
    threads(),
    currentTaskRef(nullptr),
    generation(0),
    unfinished(0),
    stopping(false)
{
    workAvailable = lock.newCondition();
    workDone = lock.newCondition();
    for ( int w = 1; w < numberOfWorkers; w++ ) {
        runnables.add(new PoolThread(this, w));
        threads.add(new java::Thread(runnables.get(w - 1)));
    }
    for ( long t = 0; t < threads.size(); t++ ) {
        threads.get(t)->start();
    }
}

WorkerPool::~WorkerPool() {
    lock.lock();
    stopping = true;
    workAvailable->signalAll();
    lock.unlock();
    for ( long t = 0; t < threads.size(); t++ ) {
        threads.get(t)->join();
        delete threads.get(t);
        delete runnables.get(t);
    }
    delete workAvailable;
    delete workDone;
}

int
WorkerPool::getNumberOfWorkers() const {
    return numberOfWorkers;
}

/**
The loop of pool thread worker: waits for a generation it has not served,
runs its task, reports the end
*/
void
WorkerPool::serve(int worker) {
    long long served = 0;
    while ( true ) {
        lock.lock();
        while ( !stopping && generation == served ) {
            workAvailable->await();
        }
        if ( stopping ) {
            lock.unlock();
            return;
        }
        served = generation;
        /// BORROW: `currentTaskRef`; valid in this function; never deleted here.
        Task *taskRef = currentTaskRef;
        lock.unlock();

        taskRef->work(worker);

        lock.lock();
        unfinished--;
        if ( unfinished == 0 ) {
            workDone->signal();
        }
        lock.unlock();
    }
}

void
WorkerPool::run(Task *taskRef) {
    if ( numberOfWorkers == 1 ) {
        taskRef->work(0);
        return;
    }
    lock.lock();
    currentTaskRef = taskRef;
    unfinished = numberOfWorkers - 1;
    generation++;
    workAvailable->signalAll();
    lock.unlock();

    taskRef->work(0);

    lock.lock();
    while ( unfinished > 0 ) {
        workDone->await();
    }
    currentTaskRef = nullptr;
    lock.unlock();
}
