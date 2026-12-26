#ifndef __JAVA_COMPARABLE__
#define __JAVA_COMPARABLE__

namespace java {

/**
Emulation of `java.lang.Comparable`: the natural order of a class.

C++ port note: the sorted collections and `sort` use the `compareTo` of any
class that has it, also when it does not implement this interface (`String`
does not, so that it has no virtual methods).
*/
template <class T>
class Comparable {
  public:
    virtual ~Comparable() {}

    /**
    @return a negative number, zero or a positive number when this object
    goes before, is equal to or goes after `other`
    */
    virtual int compareTo(const T &other) const = 0;
};

}

#endif
