#ifndef __METHOD__
#define __METHOD__

#include "java/lang/String.h"

/**
Emulation of `java.lang.reflect.Method`: a method of a class with its name.

C++ port notes: C++ can not find the methods of a class, so the program
implements this interface with a call to the method. Legacy compilers have no
templates with a variable number of types: the method has one argument, which is
a class with all of them when they are several.

- `TTarget`: class of the object.
- `TArgument`: type of the argument.
- `TResult`: type of the result.
*/
template <class TTarget, class TArgument, class TResult>
class Method {
  private:
    String name;

  public:
    explicit Method(const String &name) : name(name) {}
    virtual ~Method() {}

    const String &getName() const { return name; }

    virtual TResult invoke(TTarget &target, const TArgument &argument) = 0;
};

#endif
