#include "vsdk/toolkit/io/geometry/mgf/_MgfInputStack.h"

_MgfInputStack::_MgfInputStack(MgfIncludeResolver *inIncludeResolverRef):
    current(nullptr),
    lastInputId(0),
    includeResolverRef(inIncludeResolverRef)
{
}

_MgfInputStack::~_MgfInputStack() {
    while ( current != nullptr ) {
        pop();
    }
}

_MgfInput *
_MgfInputStack::getCurrent() const {
    return current;
}

MgfIncludeResolver *
_MgfInputStack::getIncludeResolver() const {
    return includeResolverRef;
}

void
_MgfInputStack::push(const java::String &fileName, PersistenceElement *source) {
    current = new _MgfInput(fileName, source, source, ++lastInputId, current);
}

void
_MgfInputStack::pushReference(const java::String &fileName, PersistenceElement *sourceRef) {
    current = new _MgfInput(fileName, nullptr, sourceRef, ++lastInputId, current);
}

void
_MgfInputStack::pop() {
    if ( current == nullptr ) {
        return;
    }
    /// OWN: input taken out of the stack; deleted in this function.
    _MgfInput *closed = current;
    current = closed->getPrevious();
    delete closed;
}
