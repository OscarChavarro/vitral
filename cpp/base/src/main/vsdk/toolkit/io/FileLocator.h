#ifndef __FILE_LOCATOR__
#define __FILE_LOCATOR__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/io/File.h"

class FileLocator {
  private:
    java::ArrayList<java::String> searchPaths;

  public:
    void clearSearchPaths();
    /// BORROW: `pathRef`: valid during the call; never deleted here.
    void addSearchPath(const char *pathRef);
    const java::ArrayList<java::String> &getSearchPaths() const;
    /// BORROW: `filenameRef`: valid during the call; never deleted here.
    /// OWN (return): new object, or null when no file is found; the caller deletes it.
    java::File *locate(const char *filenameRef) const;
};

#endif
