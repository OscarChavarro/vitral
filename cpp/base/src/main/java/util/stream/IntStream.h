#ifndef __JAVA_INT_STREAM__
#define __JAVA_INT_STREAM__

#include "java/util/function/IntConsumer.h"

namespace java {

/**
Emulation of `java.util.stream.IntStream`: the part that makes the loops, i.e.

    java::IntStream::range(0, n).parallel().forEach([&](int i) { ... });

A parallel loop runs in the threads of the common pool (`_CommonPool`), one for
each processor, and returns when all its calls have finished. As in Java:

- The calling thread takes part in the loop, so the action can have parallel
  loops inside.
- The calls have no order, and which thread makes each one is not known. An
  action that needs data of its own for each worker loops over the workers,
  which take the work from a shared counter.
- What the action throws reaches the caller, with its own type. When several
  calls throw, only one exception does, and the calls not started are not made.
- A stream is used once.
*/
class IntStream {
  private:
    int start;
    int end;
    bool parallelMode;
    bool linked;

    IntStream(int inStart, int inEnd);

  public:
    /** @return the numbers from `startInclusive` to `endExclusive` - 1, none when it is not greater */
    static IntStream
    range(int startInclusive, int endExclusive);

    IntStream &
    parallel();

    IntStream &
    sequential();

    bool
    isParallel() const;

    /**
    Calls `action.accept(i)` for each number.
    @throws IllegalStateException if the stream was already used
    */
    void
    forEach(const IntConsumer &action);
};

}

#endif
