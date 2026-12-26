#ifndef __JAVA_BI_CONSUMER__
#define __JAVA_BI_CONSUMER__


/**
Emulation of `java.util.function.BiConsumer`: C++98 has no lambdas, so the
callbacks are objects implementing this interface.
*/
template<class T, class U>
class BiConsumer {
  public:
    virtual ~BiConsumer() {}
    virtual void accept(T first, U second) = 0;
};


#endif
