#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialRegistry.h"

_MgfMaterialRegistry::_MgfMaterialRegistry():
    namedMaterials(),
    ownedMaterials(),
    defaultMaterialContext(MgfMaterial(), 1),
    unNamedMaterialContext(defaultMaterialContext),
    currentMaterialContextRef(&unNamedMaterialContext)
{
}

_MgfMaterialRegistry::~_MgfMaterialRegistry() {
    deleteNamedMaterials();
    currentMaterialContextRef = nullptr;
}

void
_MgfMaterialRegistry::deleteNamedMaterials() {
    for ( long i = 0; i < ownedMaterials.size(); i++ ) {
        delete ownedMaterials.get(i);
    }
    ownedMaterials.clear();
    namedMaterials.clear();
}

_MgfMaterialContext *
_MgfMaterialRegistry::find(const java::String &name) const {
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    _MgfMaterialContext * const *foundRef = namedMaterials.get(name);
    return foundRef != nullptr ? *foundRef : nullptr;
}

_MgfMaterialContext *
_MgfMaterialRegistry::create(const java::String &name) {
    /// OWN: handed to list `ownedMaterials`, handed to list `namedMaterials`, returned to the
    /// caller.
    _MgfMaterialContext *material = new _MgfMaterialContext();
    ownedMaterials.add(material);
    namedMaterials.put(name, material);
    return material;
}

_MgfMaterialContext *
_MgfMaterialRegistry::getCurrentMaterialContext() const {
    return currentMaterialContextRef;
}

void
_MgfMaterialRegistry::setCurrent(_MgfMaterialContext *materialRef) {
    currentMaterialContextRef = materialRef;
}

const _MgfMaterialContext &
_MgfMaterialRegistry::getDefaultMaterialContext() const {
    return defaultMaterialContext;
}

_MgfMaterialContext *
_MgfMaterialRegistry::selectUnnamed() {
    unNamedMaterialContext = defaultMaterialContext;
    currentMaterialContextRef = &unNamedMaterialContext;
    return currentMaterialContextRef;
}

void
_MgfMaterialRegistry::reset() {
    unNamedMaterialContext = defaultMaterialContext;
    currentMaterialContextRef = &unNamedMaterialContext;
    deleteNamedMaterials();
}
