#ifndef __JAVA_INT_CONSUMER__
#define __JAVA_INT_CONSUMER__

#include "java/util/function/_LambdaHolder.h"

namespace java {

/**
Emulation of `java.util.function.IntConsumer`: a function of one `int`
returning nothing. As `Runnable`, it is both an interface (subclasses override
`accept`) and the target of a lambda (`java::IntConsumer action = [&](int i) {
... };`), whose `accept` calls it.
*/
class IntConsumer : public _Lambda<void, int> {
  public:
    IntConsumer() : _Lambda<void, int>() {}
    IntConsumer(decltype(nullptr)) : _Lambda<void, int>() {}
    IntConsumer(const IntConsumer &other) : _Lambda<void, int>(static_cast<const _Lambda<void, int> &>(other)) {}

    template <class F>
    IntConsumer(const F &function) : _Lambda<void, int>(function) {}

    IntConsumer &
    operator=(const IntConsumer &other)
    {
        _Lambda<void, int>::operator=(other);
        return *this;
    }

    virtual ~IntConsumer() {}

    virtual void
    accept(int value) const
    {
        if ( static_cast<bool>(*this) ) {
            invoke(value);
        }
    }
};

}

#endif
