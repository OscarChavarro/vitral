#include <limits.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
// realpath, which old C libraries (i.e. libc 5) declare there
#include <unistd.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "io/FolderListing.h"
#include "java/util/ArrayList.txx"
#include "java/util/Comparator.h"

BOOLEAN FolderListing::isFolder(const String& path)
{
    struct stat status;
    return stat(path.c_str(), &status) == 0 && S_ISDIR(status.st_mode);
}

String FolderListing::normalizeFolder(const String& folder)
{
    char resolved[PATH_MAX];
    if ( realpath(folder.c_str(), resolved) != NULL ) {
        return resolved;
    }
    return folder;
}

BOOLEAN FolderListing::accepts(const ArrayList<FileSuffixFilter>& filters,
                            const String& path)
{
    if ( filters.isEmpty() || isFolder(path) ) {
        return TRUE;
    }
    File file(path.c_str());
    for ( long i = 0; i < filters.size(); i++ ) {
        if ( filters.get(i).accept(file) ) {
            return TRUE;
        }
    }
    return FALSE;
}

void FolderListing::list(const String& folder,
                         const ArrayList<FileSuffixFilter>& filters,
                         ArrayList<String>& folders,
                         ArrayList<String>& files)
{
    folders.clear();
    files.clear();
    DIR* directory = opendir(folder.c_str());
    if ( directory == NULL ) {
        return;
    }
    struct dirent* entry;
    while ( (entry = readdir(directory)) != NULL ) {
        String name = entry->d_name;
        if ( name.isEmpty() || name.charAt(0) == '.' ) {
            continue;
        }
        String path = folder + "/" + name;
        if ( isFolder(path) ) {
            folders.add(name);
        }
        else if ( accepts(filters, path) ) {
            files.add(name);
        }
    }
    closedir(directory);
    folders.sort(_NaturalOrderComparator<String>());
    files.sort(_NaturalOrderComparator<String>());
}
