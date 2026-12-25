#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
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
    searchPaths.add(String(pathRef));
}

const ArrayList<String> &
FileLocator::getSearchPaths() const
{
    return searchPaths;
}

File *
FileLocator::locate(const char *filenameRef) const
{
    /// OWN: deleted in this function, returned to the caller.
    File *candidate = new File(filenameRef);
    if (candidate->canRead()) {
        return candidate;
    }
    delete candidate;

    for (long int i = 0; i < searchPaths.size(); i++) {
        // Without a limit to the length of the path
        const String pathname = searchPaths.get(i) + "/" + filenameRef;
        candidate = new File(pathname.c_str());
        if (candidate->canRead()) {
            return candidate;
        }
        delete candidate;
    }
    return NULL;
}
