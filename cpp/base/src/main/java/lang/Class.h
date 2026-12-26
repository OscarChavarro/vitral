#ifndef __JAVA_CLASS__
#define __JAVA_CLASS__

#include "java/lang/String.h"

namespace java {

/**
Emulation of `java.lang.Class`: the name of a class and its superclass, as the
program describes them.

C++ port note: C++ does not give these data. The port uses `dynamic_cast` for
`instanceof`, and only the classes known by a `ClassLoader` are described.
*/
class Class {
  private:
    String name;
    /// BORROW: description of the superclass, or null; must outlive this one; never deleted here.
    const Class *superclassRef;

  public:
    /**
    @param name name of the class, with its packages separated by dots
    */
    /// BORROW: `superclassRef`: description of the superclass, or null; must outlive this one;
    /// never deleted here.
    explicit Class(const String &name, const Class *superclassRef = nullptr) :
        name(name), superclassRef(superclassRef) {}

    const String &getName() const { return name; }

    /**
    @return the name without packages
    */
    String getSimpleName() const { return name.substring(name.lastIndexOf('.') + 1); }

    /**
    @return the superclass, or null for the root of a hierarchy
    */
    /// BORROW (return): description given to the constructor, or null; never deleted by the caller.
    const Class *getSuperclass() const { return superclassRef; }

    /**
    @return true if `otherRef` is this class or one of its subclasses
    */
    /// BORROW: `otherRef`: valid during the call; never deleted here.
    bool
    isAssignableFrom(const Class *otherRef) const
    {
        /// BORROW: description of a superclass; valid in this loop; never deleted here.
        for ( const Class *classRef = otherRef; classRef != nullptr; classRef = classRef->superclassRef ) {
            if ( classRef == this ) {
                return true;
            }
        }
        return false;
    }
};

}

#endif
