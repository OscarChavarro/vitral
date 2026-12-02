#ifndef __FILES__
#define __FILES__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/nio/file/Path.h"

/**
C++ port of the part of `java.nio.file.Files` used by VITRAL.

C++ port note: Turbo C++ 3.0 has no exceptions, so the failures that the cpp
version throws as `IOException` are reported in the returned values.
*/
class Files {
  public:
    /**
    Reads a whole text file.
    @param outText the contents of the file, not changed when it fails
    @return false if the file could not be read (Java throws IOException)
    */
    static BOOLEAN readString(const Path &path, String &outText);

    /**
    Deletes a file, a symbolic link (not its target) or an empty directory.
    C++ has no `Files.delete` nor `File.delete`: `delete` is a reserved word.
    @param outError the message of the `IOException` that Java throws if the
    file could not be deleted; an empty string if there was no error
    @return true if the file was deleted: false if it did not exist, and also
    when there was an error
    */
    static BOOLEAN deleteIfExists(const Path &path, String &outError);

  private:
    Files();
};

#endif
