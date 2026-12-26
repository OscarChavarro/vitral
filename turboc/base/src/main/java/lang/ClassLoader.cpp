#include "java/lang/ClassLoader.h"
#include "java/lang/ClassNotFoundException.h"

ClassLoader::ClassLoader() : registry(), lock() {
}

void
ClassLoader::registerClass(const Class *typeRef) {
    lock.lock();
    registry.put(typeRef->getSimpleName(), typeRef);
    lock.unlock();
}

const Class *
ClassLoader::loadClass(const String &name) {
    lock.lock();
    /// BORROW: value of the registry, or null; valid in this function; never deleted here.
    const Class *const *foundRef = registry.get(name);
    /// BORROW: description of the caller of `registerClass`, or null; never deleted here.
    const Class *typeRef = foundRef == NULL ? NULL : *foundRef;
    lock.unlock();
    if ( typeRef == NULL ) {
        throw ClassNotFoundException(name);
    }
    return typeRef;
}

ClassLoader &
ClassLoader::getSystemClassLoader() {
    static ClassLoader systemClassLoader;
    return systemClassLoader;
}
