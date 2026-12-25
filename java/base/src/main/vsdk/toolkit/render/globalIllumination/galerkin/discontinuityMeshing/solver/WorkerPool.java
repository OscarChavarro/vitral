package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver;

import java.util.ArrayList;
import java.util.concurrent.locks.Condition;
import java.util.concurrent.locks.ReentrantLock;

/**
The threads of the parallel phases, created once and kept until the pool is
destroyed (doc/discontinuityMeshing.md, decision 15). A thread per worker
per phase made a solve of the cube create 26 thousand threads, and every
thread start and exit flushes the TLBs of the other processors (tens of
thousands of shootdown interrupts). Here run hands a task to the workers,
worker 0 being the calling thread, and returns when every worker has
finished it. The tasks are dispatched by a generation number under one
lock, so a spurious wake-up does nothing.

Java adaptation: destroy() is the counterpart of the C++ destructor; the
pool threads are daemon threads, so a pool that is never destroyed does not
keep the virtual machine alive.
*/
public final class WorkerPool {
    /** The work of one phase: called once per worker, from every worker at the same time */
    public interface Task {
        void work(int worker);
    }

    private final int numberOfWorkers;
    private final ReentrantLock lock;
    /// OWN: part of this object; released with it.
    private final Condition workAvailable;
    /// OWN: part of this object; released with it.
    private final Condition workDone;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<Thread> threads;
    /// BORROW: task of the caller of `run`; valid until `run` returns; null between runs.
    private Task currentTaskRef; // Of the current generation
    private long generation;
    private int unfinished; // Pool threads still on the current task
    private boolean stopping;

    /**
    @param inNumberOfWorkers the calling thread and inNumberOfWorkers - 1 pool threads
    */
    public WorkerPool(int inNumberOfWorkers) {
        numberOfWorkers = inNumberOfWorkers < 1 ? 1 : inNumberOfWorkers;
        lock = new ReentrantLock();
        workAvailable = lock.newCondition();
        workDone = lock.newCondition();
        threads = new ArrayList<>();
        currentTaskRef = null;
        generation = 0;
        unfinished = 0;
        stopping = false;
        for ( int w = 1; w < numberOfWorkers; w++ ) {
            final int worker = w;
            final Thread thread = new Thread(() -> serve(worker), "discontinuityMeshingWorker" + w);
            thread.setDaemon(true);
            threads.add(thread);
        }
        for ( int t = 0; t < threads.size(); t++ ) {
            threads.get(t).start();
        }
    }

    /** Stops and joins the pool threads: the counterpart of the C++ destructor */
    public void destroy() {
        lock.lock();
        try {
            stopping = true;
            workAvailable.signalAll();
        }
        finally {
            lock.unlock();
        }
        for ( int t = 0; t < threads.size(); t++ ) {
            boolean joined = false;
            while ( !joined ) {
                try {
                    threads.get(t).join();
                    joined = true;
                }
                catch ( InterruptedException e ) {
                    Thread.currentThread().interrupt();
                    joined = true;
                }
            }
        }
        threads.clear();
    }

    public int getNumberOfWorkers() {
        return numberOfWorkers;
    }

    /**
    The loop of pool thread worker: waits for a generation it has not served,
    runs its task, reports the end
    */
    private void serve(int worker) {
        long served = 0;
        while ( true ) {
            /// BORROW: `currentTaskRef`; valid in this method.
            final Task taskRef;
            lock.lock();
            try {
                while ( !stopping && generation == served ) {
                    workAvailable.awaitUninterruptibly();
                }
                if ( stopping ) {
                    return;
                }
                served = generation;
                taskRef = currentTaskRef;
            }
            finally {
                lock.unlock();
            }

            taskRef.work(worker);

            lock.lock();
            try {
                unfinished--;
                if ( unfinished == 0 ) {
                    workDone.signal();
                }
            }
            finally {
                lock.unlock();
            }
        }
    }

    /** Runs the task on every worker and waits for all of them */
    /// BORROW: `taskRef`: kept in attribute `currentTaskRef` (see its owner).
    public void run(Task taskRef) {
        if ( numberOfWorkers == 1 ) {
            taskRef.work(0);
            return;
        }
        lock.lock();
        try {
            currentTaskRef = taskRef;
            unfinished = numberOfWorkers - 1;
            generation++;
            workAvailable.signalAll();
        }
        finally {
            lock.unlock();
        }

        taskRef.work(0);

        lock.lock();
        try {
            while ( unfinished > 0 ) {
                workDone.awaitUninterruptibly();
            }
            currentTaskRef = null;
        }
        finally {
            lock.unlock();
        }
    }
}
