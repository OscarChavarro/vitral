#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FileLocator.h"

void
FileLocator::clearSearchPaths()
{
    searchPaths.clear();
}

void
FileLocator::addSearchPath(const char *pathRef)
{
    searchPaths.add(java::String(pathRef));
}

const java::ArrayList<java::String> &
FileLocator::getSearchPaths() const
{
    return searchPaths;
}

java::File *
FileLocator::locate(const char *filenameRef) const
{
    /// OWN: deleted in this function, returned to the caller.
    java::File *candidate = new java::File(filenameRef);
    if (candidate->canRead()) {
        return candidate;
    }
    delete candidate;

    for (long int i = 0; i < searchPaths.size(); i++) {
        // Without a limit to the length of the path
        const java::String pathname = searchPaths.get(i) + "/" + filenameRef;
        candidate = new java::File(pathname.c_str());
        if (candidate->canRead()) {
            return candidate;
        }
        delete candidate;
    }
    return nullptr;
}
