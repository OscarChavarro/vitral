#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/GzipPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfFileIncludeResolver.h"

PersistenceElement *
MgfFileIncludeResolver::open(const java::String &name) {
    /// OWN: handed to `compressed`, returned to the caller.
    FilePersistenceElement *file = FilePersistenceElement::open(name.c_str(), FilePersistenceElement::OPEN_READ);
    if ( file == nullptr ) {
        Logger::reportMessage("MgfFileIncludeResolver", Logger::ERROR, "open",
            java::String::format("Can't open file '%s' for reading", name.c_str()));
        return nullptr;
    }
    if ( GzipPersistenceElement::startsWithGzipMagic(file) ) {
        return GzipPersistenceElement::of(file);
    }
    return file;
}
