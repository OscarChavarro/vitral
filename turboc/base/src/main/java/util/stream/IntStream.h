#ifndef __JAVA_INT_STREAM__
#define __JAVA_INT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/function/IntConsumer.h"

/**
Emulation of `java.util.stream.IntStream`: the part that makes the loops, i.e.

    IntStream::range(0, n).parallel().forEach(action);

A parallel loop runs in the threads of the common pool (`_CommonPool`), one for
each processor, and returns when all its calls have finished. Without POSIX
threads it runs in the calling thread. As in Java:

- The calling thread takes part in the loop, so the action can have parallel
  loops inside.
- The calls have no order, and which thread makes each one is not known. An
  action that needs data of its own for each worker loops over the workers,
  which take the work from a shared counter.
- A failure reaches the caller. When several calls throw, only one exception
  does, and the calls not started are not made.
- A stream is used once.

C++ port notes: the numbers are `long`, as `int` has 16 bits in Turbo C++ 3.0.
C++98 can not take an exception to another thread, so a parallel loop throws a
`RuntimeException` with the message of the one of the action.
*/
class IntStream {
  private:
    long start;
    long end;
    BOOLEAN parallelMode;
    BOOLEAN linked;

    IntStream(long inStart, long inEnd);

  public:
    /** @return the numbers from `startInclusive` to `endExclusive` - 1, none when it is not greater */
    static IntStream range(long startInclusive, long endExclusive);

    IntStream &parallel();

    IntStream &sequential();

    BOOLEAN isParallel() const;

    /**
    Calls `action.accept(i)` for each number. In a parallel stream, from
    several threads at the same time.
    @throws IllegalStateException if the stream was already used
    */
    void forEach(IntConsumer &action);
};


#endif
