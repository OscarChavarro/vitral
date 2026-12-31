#ifndef __REFINEMENT_THREADS__
#define __REFINEMENT_THREADS__

#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/util/stream/IntStream.h"

/**
The threads of a parallel Jacobi iteration, that share the blocks of a range.
A block is given to the first worker that asks for it, so what the workers do
must not depend on who does it.
*/
class RefinementThreads {
  private:
    const int numberOfThreads;

    // Not copyable: declared, not defined
    RefinementThreads(const RefinementThreads &);
    RefinementThreads &operator=(const RefinementThreads &);

    static void
    reportFailure();

  public:
    explicit RefinementThreads(int inNumberOfThreads);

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
        java::AtomicLong next(0);
        const java::IntConsumer takeBlocks = [&](int worker) {
            for ( long int first = next.getAndAdd(blockSize); first < size; first = next.getAndAdd(blockSize) ) {
                body(worker, first, first + blockSize < size ? first + blockSize : size);
            }
        };
        try {
            java::IntStream::range(0, size <= blockSize ? 1 : numberOfThreads).parallel().forEach(takeBlocks);
        }
        catch ( ... ) {
            reportFailure();
        }
    }
};

#endif
