#include <errno.h>
#include <stdio.h>
#include <string.h>
#ifdef __TURBOC__
#include <dir.h>
#else
#include <unistd.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/lang/StringBuilder.h"
#include "java/nio/file/Files.h"

BOOLEAN
Files::readString(const Path &path, String &outText)
{
    const String name = path.toString();
    File file(name);
    if ( !file.isFile() ) {
        return FALSE;
    }
    FileInputStream input(name.c_str());
    if ( !input.getFD().valid() ) {
        return FALSE;
    }
    StringBuilder text;
    char buffer[4096];
    int count;
    BOOLEAN failed = FALSE;
    try {
        while ( (count = input.read(((unsigned char *)(buffer)), 0, ((int)(sizeof(buffer))))) > 0 ) {
            text.append(buffer, 0, count);
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        failed = TRUE;
    }
#endif
    input.close();
    if ( failed ) {
        return FALSE;
    }
    outText = text.toString();
    return TRUE;
}

BOOLEAN
Files::deleteIfExists(const Path &path, String &outError)
{
    outError = "";
    // As in Java, the empty path is the current directory
    String name = path.toString();
    if ( name.isEmpty() ) {
        name = ".";
    }
    const String platformName = File::toPlatformName(name);
    if ( remove(platformName.c_str()) == 0 ) {
        return TRUE;
    }
    const int error = errno;
    if ( error == ENOENT ) {
        return FALSE;
    }
    // In some C libraries (i.e. the one of Turbo C++) `remove` only deletes
    // files
    if ( rmdir(platformName.c_str()) == 0 ) {
        return TRUE;
    }
    outError = name + ": " + strerror(error);
    return FALSE;
}
