#ifndef __JAVA_INT_CONSUMER__
#define __JAVA_INT_CONSUMER__


/**
Emulation of `java.util.function.IntConsumer`: C++98 has neither lambdas nor
method references, so callbacks are objects implementing this interface. The
value is a `long`, as `int` has 16 bits in Turbo C++ 3.0.
*/
class IntConsumer {
  public:
    virtual ~IntConsumer() {}
    virtual void accept(long value) = 0;
};


#endif
