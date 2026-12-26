#ifndef __JAVA_METHOD__
#define __JAVA_METHOD__

#include "java/lang/String.h"
#include "java/util/function/_LambdaHolder.h"

namespace java {

/**
Emulation of `java.lang.reflect.Method`: a method of a class with its name.

C++ port note: C++ can not find the methods of a class, so the program gives a
function that calls it, with the target as the first argument. An exception of
the method goes through `invoke` as it is (Java throws an
`InvocationTargetException` with it as its cause).
@tparam TTarget class of the object
@tparam TResult type of the result
@tparam A types of the arguments
*/
template <class TTarget, class TResult, class... A>
class Method {
  private:
    class Invoker : public _Lambda<TResult, TTarget &, A...> {
      public:
        template <class F>
        explicit Invoker(const F &function) : _Lambda<TResult, TTarget &, A...>(function) {}

        TResult
        call(TTarget &target, A... arguments) const
        {
            return this->invoke(target, arguments...);
        }
    };

    String name;
    Invoker invoker;

  public:
    template <class F>
    Method(const String &name, const F &function) : name(name), invoker(function) {}

    const String &getName() const { return name; }

    TResult
    invoke(TTarget &target, A... arguments) const
    {
        return invoker.call(target, arguments...);
    }
};

}

#endif
