#ifndef __FILES__
#define __FILES__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/nio/file/Path.h"
#include "java/nio/file/StandardCopyOption.h"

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
    Reads a whole file.
    @param outLengthRef the number of bytes of the file (C++ has no
    `byte[].length`)
    @return the bytes, in an array owned by the caller (`delete[]`), or NULL
    if the file could not be read (Java throws IOException)
    */
    /// BORROW: `outLengthRef`: valid during the call; never deleted here.
    /// OWN (return): new array; the caller releases it with `delete[]`.
    static unsigned char *readAllBytes(const Path &path, int *outLengthRef);

    /**
    Writes the bytes as the whole content of a file, which is created if it
    did not exist.
    @return false if the file could not be created or written (Java throws
    IOException)
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    static BOOLEAN write(const Path &path, const unsigned char *bytesRef, int length);

    /**
    Copies a file to another one, which must not exist.
    Deviation from Java: directories are not copied (Java creates an empty
    one), nor the permissions of the file.
    @return false if `target` exists or the file could not be copied (Java
    throws IOException)
    */
    static BOOLEAN copy(const Path &source, const Path &target);

    /**
    As the other `copy`, with the options of Java (one, as VITRAL has only
    `REPLACE_EXISTING`).
    */
    static BOOLEAN copy(const Path &source, const Path &target, StandardCopyOption option);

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

    // As in Java, the empty path is the current directory
    static String systemName(const Path &path);
};

#endif
