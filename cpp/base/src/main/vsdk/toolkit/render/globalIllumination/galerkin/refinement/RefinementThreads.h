#ifndef __REFINEMENT_THREADS__
#define __REFINEMENT_THREADS__

#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerPool.h"

/**
The threads of a parallel Jacobi iteration, that share the blocks of a range.
A block is given to the first worker that asks for it, so what the workers do
must not depend on who does it.
*/
class RefinementThreads {
  private:
    /** Hands out the blocks of a range to the workers of a pool */
    template <class F>
    class BlockTask final : public WorkerPool::Task {
      private:
        const long int size;
        const long int blockSize;
        /// BORROW: function of the caller of `forBlocks`; valid until it returns.
        const F &bodyRef;
        java::AtomicLong next;
        java::AtomicLong failures;

      public:
        BlockTask(long int inSize, long int inBlockSize, const F &inBody) :
            size(inSize), blockSize(inBlockSize), bodyRef(inBody), next(0), failures(0)
        {
        }

        void
        work(int worker) override
        {
            // An exception must not leave a thread of the pool
            try {
                for ( long int first = next.getAndAdd(blockSize); first < size; first = next.getAndAdd(blockSize) ) {
                    bodyRef(worker, first, first + blockSize < size ? first + blockSize : size);
                }
            }
            catch ( ... ) {
                failures.incrementAndGet();
                next.set(size);
            }
        }

        bool
        hasFailed() const
        {
            return failures.get() > 0;
        }
    };

    WorkerPool pool;

    // Not copyable: declared, not defined
    RefinementThreads(const RefinementThreads &);
    RefinementThreads &operator=(const RefinementThreads &);

    static void
    reportFailure();

  public:
    explicit RefinementThreads(int numberOfThreads);

    int
    getNumberOfThreads() const;

    /**
    Calls `body(worker, first, end)` for the blocks [first, end) of
    [0, size), and waits for all of them. One block is run by the caller. A
    failure of a worker is a fatal error.
    */
    template <class F>
    void
    forBlocks(long int size, long int blockSize, const F &body)
    {
        BlockTask<F> task(size, blockSize, body);
        if ( size <= blockSize ) {
            task.work(0);
        } else {
            pool.run(&task);
        }
        if ( task.hasFailed() ) {
            reportFailure();
        }
    }
};

#endif
