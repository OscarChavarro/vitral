#include <errno.h>
#include <stdio.h>
#include <string.h>
#ifdef __TURBOC__
#include <dir.h>
#else
#include <unistd.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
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

unsigned char *
Files::readAllBytes(const Path &path, int *outLengthRef)
{
    const String name = systemName(path);
    File file(name);
    if ( !file.isFile() ) {
        return NULL;
    }
    FileInputStream input(name.c_str());
    if ( !input.getFD().valid() ) {
        return NULL;
    }
    ByteArrayOutputStream content;
    unsigned char buffer[4096];
    int count;
    BOOLEAN failed = FALSE;
    try {
        while ( (count = input.read(buffer, 0, ((int)(sizeof(buffer))))) > 0 ) {
            content.write(buffer, 0, count);
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        failed = TRUE;
    }
#endif
    input.close();
    if ( failed ) {
        return NULL;
    }
    *outLengthRef = content.size();
    /// OWN: returned to the caller.
    unsigned char *bytes = new unsigned char[content.size() > 0 ? content.size() : 1];
    if ( content.size() > 0 ) {
        memcpy(bytes, content.toByteArray(), ((size_t)(content.size())));
    }
    return bytes;
}

BOOLEAN
Files::write(const Path &path, const unsigned char *bytesRef, int length)
{
    const String name = systemName(path);
    FileOutputStream output(name.c_str());
    if ( !output.getFD().valid() ) {
        return FALSE;
    }
    BOOLEAN failed = FALSE;
    try {
        output.write(bytesRef, 0, length);
        output.close();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        failed = TRUE;
    }
#endif
    return failed ? FALSE : TRUE;
}

BOOLEAN
Files::copy(const Path &source, const Path &target)
{
    const String sourceName = systemName(source);
    const String targetName = systemName(target);
    File sourceFile(sourceName);
    File targetFile(targetName);
    if ( !sourceFile.isFile() ) {
        return FALSE;
    }
    if ( sourceName.equals(targetName) ) {
        // As in Java, a file copied over itself does not change
        return TRUE;
    }
    if ( targetFile.exists() ) {
        return FALSE;
    }
    FileInputStream input(sourceName.c_str());
    if ( !input.getFD().valid() ) {
        return FALSE;
    }
    FileOutputStream output(targetName.c_str());
    if ( !output.getFD().valid() ) {
        return FALSE;
    }
    unsigned char buffer[4096];
    int count;
    BOOLEAN failed = FALSE;
    try {
        while ( (count = input.read(buffer, 0, ((int)(sizeof(buffer))))) > 0 ) {
            output.write(buffer, 0, count);
        }
        output.close();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        failed = TRUE;
    }
#endif
    if ( failed ) {
        output.dispose();
        const String platformName = File::toPlatformName(targetName);
        remove(platformName.c_str());
        return FALSE;
    }
    return TRUE;
}

BOOLEAN
Files::copy(const Path &source, const Path &target, StandardCopyOption option)
{
    const String sourceName = systemName(source);
    File sourceFile(sourceName);
    if ( option == REPLACE_EXISTING && sourceFile.isFile() && sourceFile.canRead() &&
         !sourceName.equals(systemName(target)) ) {
        String error;
        deleteIfExists(target, error);
    }
    return copy(source, target);
}

BOOLEAN
Files::deleteIfExists(const Path &path, String &outError)
{
    outError = "";
    const String name = systemName(path);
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

String
Files::systemName(const Path &path)
{
    String name = path.toString();
    if ( name.isEmpty() ) {
        name = ".";
    }
    return name;
}
