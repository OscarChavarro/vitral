#ifndef __JAVA_LONG_ADDER__
#define __JAVA_LONG_ADDER__

#include "java/lang/String.h"
#include "java/util/concurrent/atomic/AtomicLong.h"

namespace java {

/**
Emulation of `java.util.concurrent.atomic.LongAdder`: a sum that several
threads add to.

C++ port note: it is one atomic number (Java spreads the sum over several ones
for many threads).
*/
class LongAdder {
  private:
    AtomicLong value;

    LongAdder(const LongAdder &other);
    LongAdder &operator=(const LongAdder &other);

  public:
    LongAdder() : value(0) {}

    void add(long long delta) { value.addAndGet(delta); }
    void increment() { value.addAndGet(1); }
    void decrement() { value.addAndGet(-1); }
    long long sum() const { return value.get(); }
    void reset() { value.set(0); }
    long long sumThenReset() { return value.getAndSet(0); }
    String toString() const { return String::valueOf(sum()); }
};

}

#endif
