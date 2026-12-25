#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeType.h"

WrlNodeType::WrlNodeType(
    const java::String &inName,
    const java::ArrayList<WrlFieldDeclaration> &inDeclarations,
    const WrlPrototype *inPrototypeRef,
    bool inScript):
    name(inName),
    declarations(inDeclarations),
    prototypeRef(inPrototypeRef),
    script(inScript)
{
}

const java::String &
WrlNodeType::getName() const
{
    return name;
}

int
WrlNodeType::getDeclarationCount() const
{
    return static_cast<int>(declarations.size());
}

const WrlFieldDeclaration &
WrlNodeType::getDeclaration(int index) const
{
    return declarations.get(index);
}

const WrlFieldDeclaration *
WrlNodeType::findDeclaration(const java::String &fieldName) const
{
    return findIn(declarations, fieldName);
}

const WrlFieldDeclaration *
WrlNodeType::findEventIn(const java::String &eventName) const
{
    return findEventInIn(declarations, eventName);
}

const WrlFieldDeclaration *
WrlNodeType::findEventOut(const java::String &eventName) const
{
    return findEventOutIn(declarations, eventName);
}

const WrlPrototype *
WrlNodeType::getPrototype() const
{
    return prototypeRef;
}

bool
WrlNodeType::isBuiltIn() const
{
    return prototypeRef == nullptr;
}

bool
WrlNodeType::isScript() const
{
    return script;
}

const WrlFieldDeclaration *
WrlNodeType::findIn(const java::ArrayList<WrlFieldDeclaration> &list, const java::String &fieldName)
{
    for ( long i = 0; i < list.size(); i++ ) {
        if ( list.get(i).getName().equals(fieldName) ) {
            return &list.get(i);
        }
    }
    return nullptr;
}

const WrlFieldDeclaration *
WrlNodeType::findEventInIn(const java::ArrayList<WrlFieldDeclaration> &list, const java::String &eventName)
{
    /// BORROW: result of `WrlNodeType::findIn`; valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = findIn(list, eventName);
    if ( declarationRef != nullptr && declarationRef->receivesEvents() ) {
        return declarationRef;
    }
    if ( eventName.startsWith("set_") ) {
        declarationRef = findIn(list, eventName.substring(4));
        if ( declarationRef != nullptr && declarationRef->getAccess() == WRL_EXPOSED_FIELD ) {
            return declarationRef;
        }
    }
    return nullptr;
}

const WrlFieldDeclaration *
WrlNodeType::findEventOutIn(const java::ArrayList<WrlFieldDeclaration> &list, const java::String &eventName)
{
    /// BORROW: result of `WrlNodeType::findIn`; valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = findIn(list, eventName);
    if ( declarationRef != nullptr && declarationRef->sendsEvents() ) {
        return declarationRef;
    }
    const java::String suffix("_changed");
    if ( eventName.endsWith(suffix) && eventName.length() > suffix.length() ) {
        declarationRef = findIn(list, eventName.substring(0, eventName.length() - suffix.length()));
        if ( declarationRef != nullptr && declarationRef->getAccess() == WRL_EXPOSED_FIELD ) {
            return declarationRef;
        }
    }
    return nullptr;
}
