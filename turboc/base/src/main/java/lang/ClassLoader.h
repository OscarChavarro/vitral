#ifndef __CLASS_LOADER__
#define __CLASS_LOADER__

#include "java/lang/Class.h"
#include "java/lang/String.h"
#include "java/util/HashMap.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

/**
Emulation of `java.lang.ClassLoader`: gives the description of a class from its
name.

C++ port note: there are no classes to load, so it knows the ones that the
program registers. The descriptions of this port only have the simple name.
*/
class ClassLoader {
  private:
    /// BORROW: values: descriptions of the caller; must outlive this object; never deleted here.
    HashMap<String, const Class *> registry;
    ReentrantLock lock;

    ClassLoader(const ClassLoader &other);
    ClassLoader &operator=(const ClassLoader &other);

  public:
    ClassLoader();

    /**
    Makes a class known by its name.
    */
    /// BORROW: `typeRef`: description of the caller; must outlive this object; never deleted here.
    void
    registerClass(const Class *typeRef);

    /**
    @throws ClassNotFoundException when no class was registered with the name
    */
    /// BORROW (return): description given to `registerClass`; never deleted by the caller.
    const Class *
    loadClass(const String &name);

    /**
    @return the class loader of the program, always the same one
    */
    static ClassLoader &
    getSystemClassLoader();
};

#endif
